#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/exponential.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>
#include <glm/trigonometric.hpp>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <initializer_list>
#include <string>
#include <vector>

#include "Config.h"
#include "audio/AudioSystem.h"
#include "core/Input.h"
#include "core/Paths.h"
#include "core/Time.h"
#include "core/Window.h"
#include "render/Mesh.h"
#include "render/Shader.h"
#include "render/ShadowMap.h"
#include "render/Skybox.h"
#include "render/Texture.h"
#include "scene/Camera.h"
#include "scene/Collision.h"
#include "scene/DayCycle.h"
#include "scene/Scene.h"
#include "scene/Spline.h"

namespace {

// Colisão: no chão, a câmera é um círculo de raio kCameraRadius. Empurra a
// câmera para fora dos obstáculos e para dentro do terreno.
void keepCameraOutOfObstacles(Camera& camera, const std::vector<Circle>& obstacles) {
    glm::vec3 position = camera.position();
    glm::vec2 groundPosition(position.x, position.z);
    groundPosition = pushOutOfCircles(groundPosition, config::kCameraRadius, obstacles);
    groundPosition = clampToTerrain(groundPosition, config::kCameraRadius, config::kTerrainSize);
    camera.setPosition(glm::vec3(groundPosition.x, position.y, groundPosition.y));
}

// Lê o mouse e as teclas WASD/Shift e move a câmera, sem atravessar os
// obstáculos nem sair do terreno.
void updateCamera(Camera& camera, const Input& input, const std::vector<Circle>& obstacles,
                  float deltaTime) {
    camera.rotate(input.mouseDelta());

    glm::vec2 direction(0.0f);  // x: direita/esquerda, y: frente/trás
    if (input.isKeyDown(GLFW_KEY_W)) direction.y += 1.0f;
    if (input.isKeyDown(GLFW_KEY_S)) direction.y -= 1.0f;
    if (input.isKeyDown(GLFW_KEY_D)) direction.x += 1.0f;
    if (input.isKeyDown(GLFW_KEY_A)) direction.x -= 1.0f;

    float speed = config::kMoveSpeed;
    if (input.isKeyDown(GLFW_KEY_LEFT_SHIFT) || input.isKeyDown(GLFW_KEY_RIGHT_SHIFT)) {
        speed *= config::kRunMultiplier;
    }

    // Anda em passos pequenos, checando a colisão a cada passo. Assim nem um
    // quadro lento (deltaTime grande) deixa a câmera pular uma cerca fina.
    float distance = speed * deltaTime;
    int steps = std::max(1, static_cast<int>(std::ceil(distance / config::kCollisionStep)));
    for (int i = 0; i < steps; i++) {
        camera.moveOnGround(direction, distance / static_cast<float>(steps));
        keepCameraOutOfObstacles(camera, obstacles);
    }
}

// true se alguma tecla de andar (WASD) estiver pressionada.
bool isMoveKeyDown(const Input& input) {
    return input.isKeyDown(GLFW_KEY_W) || input.isKeyDown(GLFW_KEY_A) ||
           input.isKeyDown(GLFW_KEY_S) || input.isKeyDown(GLFW_KEY_D);
}

// Trajeto do passeio de câmera (Aula 12): curva Catmull-Rom fechada que passa
// por 8 pontos em volta da fazenda, a 6..14 unidades de altura. A curva passa
// exatamente por cada ponto e tem tangente contínua, então o voo não dá trancos.
CatmullRomSpline createTourPath() {
    return CatmullRomSpline({
        {-36.0f, 9.0f, -2.0f},    // sudoeste do curral
        {-38.0f, 12.0f, -24.0f},  // noroeste do curral
        {-16.0f, 14.0f, -40.0f},  // atrás da casa
        {12.0f, 13.0f, -44.0f},   // atrás do celeiro
        {42.0f, 11.0f, -24.0f},   // ao lado do moinho
        {36.0f, 7.0f, 0.0f},      // sobre as plantações
        {12.0f, 6.0f, 8.0f},      // de frente para a fazenda
        {-14.0f, 8.0f, 8.0f},     // de frente para o curral
    }, true);
}

// Envia para os shaders de iluminação tudo o que é igual para todos os objetos
// no quadro: câmera, sol, sombra, lanterna, luzes pontuais e neblina.
struct FrameLighting {
    glm::mat4 view;
    glm::mat4 projection;
    glm::mat4 lightSpace;
    glm::vec3 eyePosition;
    glm::vec3 eyeFront;
    SunLighting sun;
    bool shadowsOn;
    bool spotlightOn;
    const std::vector<glm::vec3>* pointLights = nullptr;
};

void setFrameUniforms(const Shader& shader, const FrameLighting& frame) {
    static constexpr const char* kPointPosUniforms[config::kMaxPointLights] = {
        "uPointLightPositions[0]",
        "uPointLightPositions[1]",
        "uPointLightPositions[2]",
        "uPointLightPositions[3]",
    };
    static constexpr const char* kPointColUniforms[config::kMaxPointLights] = {
        "uPointLightColors[0]",
        "uPointLightColors[1]",
        "uPointLightColors[2]",
        "uPointLightColors[3]",
    };
    shader.use();
    shader.setMat4("uView", frame.view);
    shader.setMat4("uProjection", frame.projection);
    shader.setInt("uTexture", 0);     // cores na unidade 0
    shader.setInt("uShadowMap", 1);   // mapa de sombras na unidade 1
    shader.setVec3("uCameraPosition", frame.eyePosition);

    // Sol e luz ambiente, calculados a partir da elevação do sol
    shader.setVec3("uSunDirection", frame.sun.direction);
    shader.setVec3("uSunColor", frame.sun.sunColor);
    shader.setVec3("uSkyAmbient", frame.sun.skyAmbient);
    shader.setVec3("uGroundAmbient", frame.sun.groundAmbient);
    shader.setFloat("uShininess", config::kShininess);
    shader.setFloat("uSpecularStrength", config::kSpecularStrength);

    shader.setMat4("uLightSpaceMatrix", frame.lightSpace);
    shader.setInt("uEnableShadows", frame.shadowsOn ? 1 : 0);
    shader.setFloat("uShadowStrength", frame.sun.shadowStrength);

    // Lanterna: sai do olho e aponta para onde a câmera olha. Os ângulos vão
    // como cossenos para o shader comparar direto com um produto escalar.
    shader.setInt("uSpotEnabled", frame.spotlightOn ? 1 : 0);
    shader.setVec3("uSpotPosition", frame.eyePosition);
    shader.setVec3("uSpotDirection", frame.eyeFront);
    shader.setVec3("uSpotColor", config::kSpotColor);
    shader.setFloat("uSpotCutOff", std::cos(glm::radians(config::kSpotInnerAngle)));
    shader.setFloat("uSpotOuterCutOff", std::cos(glm::radians(config::kSpotOuterAngle)));

    // Luzes pontuais internas (lampiões da Casa, Celeiro e Moinho)
    int pointCount = frame.pointLights
                         ? std::min(static_cast<int>(frame.pointLights->size()),
                                    config::kMaxPointLights)
                         : 0;
    shader.setInt("uPointLightCount", pointCount);
    for (int i = 0; i < pointCount; i++) {
        shader.setVec3(kPointPosUniforms[i], (*frame.pointLights)[static_cast<std::size_t>(i)]);
        shader.setVec3(kPointColUniforms[i], config::kPointLightColor);
    }

    shader.setVec3("uFogColor", frame.sun.fogColor);
    shader.setFloat("uFogStart", config::kFogStart);
    shader.setFloat("uFogEnd", config::kFogEnd);
}

// Opções da linha de comando, úteis para testar e para tirar fotos da cena:
//   --scene <arquivo>                   usa outro arquivo de cena
//   --camera <x> <y> <z> <yaw> <pitch>  posição e direção iniciais da câmera
//   --sun <graus>                       elevação inicial do sol em graus
//   --spotlight                         inicia com a lanterna ligada
//   --wireframe                         inicia em modo wireframe
//   --screenshot <arquivo.png>          salva uma captura da cena e fecha
struct Options {
    std::string sceneFile = projectPath(config::kSceneFile);
    glm::vec3 cameraPosition = config::kCameraStart;
    float cameraYaw = config::kCameraStartYaw;
    float cameraPitch = 0.0f;
    bool hasSunDegrees = false;
    float sunDegrees = 0.0f;
    bool spotlight = false;
    bool wireframe = false;
    std::string screenshotPath;
};

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--scene" && i + 1 < argc) {
            options.sceneFile = argv[++i];
        } else if (arg == "--camera" && i + 5 < argc) {
            options.cameraPosition = glm::vec3(std::strtof(argv[i + 1], nullptr),
                                               std::strtof(argv[i + 2], nullptr),
                                               std::strtof(argv[i + 3], nullptr));
            options.cameraYaw = std::strtof(argv[i + 4], nullptr);
            options.cameraPitch = std::strtof(argv[i + 5], nullptr);
            i += 5;
        } else if (arg == "--sun" && i + 1 < argc) {
            options.hasSunDegrees = true;
            options.sunDegrees = std::strtof(argv[++i], nullptr);
        } else if (arg == "--spotlight") {
            options.spotlight = true;
        } else if (arg == "--wireframe") {
            options.wireframe = true;
        } else if (arg == "--screenshot" && i + 1 < argc) {
            options.screenshotPath = argv[++i];
        } else {
            std::fprintf(stderr, "Aviso: opção desconhecida ou incompleta: %s\n", arg.c_str());
        }
    }
    return options;
}

bool saveFramebufferPng(const std::string& path, int width, int height) {
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    stbi_flip_vertically_on_write(1);
    return stbi_write_png(path.c_str(), width, height, 4, pixels.data(), width * 4) != 0;
}

std::string buildWindowTitle(int fps, bool tourActive, bool spotlightOn, bool wireframe,
                             const std::string& interactionPrompt) {
    std::string title = std::string(config::kWindowTitle) + " | " + std::to_string(fps) + " FPS";
    if (tourActive) {
        title += " [Tour]";
    }
    if (spotlightOn) {
        title += " [Lanterna]";
    }
    if (wireframe) {
        title += " [Wireframe]";
    }
    if (!interactionPrompt.empty()) {
        title += " | " + interactionPrompt;
    }
    return title;
}

void renderShadowPass(const ShadowMap& shadowMap, const Scene& scene, const Shader& shadowShader,
                      const Shader& instancedShadowShader, const Shader& skinnedShadowShader,
                      const glm::mat4& lightSpace, int fbWidth, int fbHeight) {
    shadowMap.beginPass();
    for (const Shader* shader : {&shadowShader, &instancedShadowShader, &skinnedShadowShader}) {
        shader->use();
        shader->setMat4("uLightSpaceMatrix", lightSpace);
    }
    // O chão não projeta sombra em nada (está embaixo de tudo).
    scene.drawShadow(shadowShader, instancedShadowShader, skinnedShadowShader);
    shadowMap.endPass(fbWidth, fbHeight);
}

void renderScenePass(const FrameLighting& frame, const Shader& basicShader,
                     const Shader& instancedShader, const Shader& skinnedShader,
                     const ShadowMap& shadowMap, const Mesh& ground, const Texture& groundTexture,
                     const Scene& scene, const Skybox& skybox, bool wireframe) {
    // O fundo usa a cor da neblina (só aparece se o céu não carregar).
    glm::vec3 clearColor = glm::pow(frame.sun.fogColor, glm::vec3(1.0f / 2.2f));
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    setFrameUniforms(basicShader, frame);
    setFrameUniforms(instancedShader, frame);
    setFrameUniforms(skinnedShader, frame);
    shadowMap.bindDepthTexture(1);

    // Wireframe: rasteriza só as arestas dos triângulos.
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    // Chão: já está na posição certa, então a matriz do modelo é a identidade.
    basicShader.use();
    basicShader.setMat4("uModel", glm::mat4(1.0f));
    basicShader.setMat3("uNormalMatrix", glm::mat3(1.0f));
    basicShader.setVec3("uMaterialColor", glm::vec3(1.0f));
    basicShader.setInt("uUseTexture", 1);
    basicShader.setFloat("uSpecularStrength", 0.0f);  // grama é fosca: sem brilho
    groundTexture.bind(0);
    ground.draw();

    // Construções, cercas, plantas e animais do scene.txt
    basicShader.setFloat("uSpecularStrength", config::kSpecularStrength);
    scene.draw(basicShader, instancedShader, skinnedShader);

    // O céu volta a ser preenchido; ele vai por último e só aparece onde nada foi desenhado.
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    skybox.draw(frame.view, frame.projection, frame.sun.skyTint);
}

}  // namespace

int main(int argc, char** argv) {
    Options options = parseOptions(argc, argv);
    try {
        // A janela vem primeiro: ela cria o contexto OpenGL. Os objetos
        // abaixo usam o OpenGL e, por serem criados depois, são destruídos
        // antes da janela, enquanto o contexto ainda existe.
        Window window(config::kWindowWidth, config::kWindowHeight, config::kWindowTitle);
        Input input(window.handle());
        Time time;

        // Teste de profundidade: o que está mais perto esconde o que está atrás.
        glEnable(GL_DEPTH_TEST);

        Shader basicShader(projectPath("shaders/basic.vert"), projectPath("shaders/basic.frag"));
        // Objetos estáticos em lote: mesmo fragment shader, matriz de modelo por instância.
        Shader instancedShader(projectPath("shaders/instanced.vert"),
                               projectPath("shaders/basic.frag"));
        // Animais animados: mesmo fragment shader, vertex shader com ossos (etapa 9).
        Shader skinnedShader(projectPath("shaders/skinned.vert"), projectPath("shaders/basic.frag"));
        // Passo de sombra: só profundidade, estático, instanciado e com ossos.
        Shader shadowShader(projectPath("shaders/shadow.vert"), projectPath("shaders/shadow.frag"));
        Shader instancedShadowShader(projectPath("shaders/shadow_instanced.vert"),
                                     projectPath("shaders/shadow.frag"));
        Shader skinnedShadowShader(projectPath("shaders/shadow_skinned.vert"),
                                   projectPath("shaders/shadow.frag"));
        ShadowMap shadowMap(config::kShadowMapSize);

        Mesh ground = Mesh::createPlane(config::kTerrainSize, config::kGroundTextureTile);
        Texture groundTexture;
        std::string groundTexturePath = projectPath(config::kGroundTexture);
        if (!groundTexture.loadFromFile(groundTexturePath)) {
            std::fprintf(stderr, "Aviso: textura do chão não encontrada em %s; usando um xadrez.\n",
                         groundTexturePath.c_str());
            groundTexture.createCheckerboard(config::kGroundFallbackColorA,
                                             config::kGroundFallbackColorB);
        }

        Scene scene;
        scene.load(options.sceneFile);

        // Carrega o som de cada animal (e o som opcional de porta, se existir) uma única vez.
        AudioSystem audio;
        for (const auto& animal : scene.animals()) {
            audio.load(animal->soundPath());
        }
        for (const auto& door : scene.doors()) {
            if (std::ifstream(door->soundPath()).good()) {
                audio.load(door->soundPath());
            }
        }

        Skybox skybox(projectPath(config::kSkyTexture));

        Camera camera(options.cameraPosition, options.cameraYaw, options.cameraPitch);
        std::string title;  // título atual da janela, para só trocar quando mudar

        // Modos ligados pelo teclado (ou pela linha de comando)
        float sunElevation = options.hasSunDegrees
                                 ? std::clamp(glm::radians(options.sunDegrees),
                                              config::kSunMinElevation, config::kSunMaxElevation)
                                 : initialSunElevation();  // J abaixa, K levanta
        bool spotlightOn = options.spotlight;              // F: lanterna
        bool wireframe = options.wireframe;                // V: só as arestas
        bool tourActive = false;                           // C: passeio pela curva
        float tourT = 0.0f;                                // posição na curva, de 0 a 1
        const CatmullRomSpline tourPath = createTourPath();
        int framesRendered = 0;

        // Loop principal: cada volta desenha um quadro.
        while (!window.shouldClose()) {
            // 1. Ler a entrada
            input.update();
            if (input.isKeyDown(GLFW_KEY_ESCAPE)) {
                window.close();
            }
            if (input.wasKeyPressed(GLFW_KEY_F)) {
                spotlightOn = !spotlightOn;
            }
            if (input.wasKeyPressed(GLFW_KEY_V)) {
                wireframe = !wireframe;
            }
            if (input.wasKeyPressed(GLFW_KEY_C)) {
                tourActive = !tourActive;
                tourT = 0.0f;
            }
            if (tourActive && isMoveKeyDown(input)) {
                tourActive = false;  // andar devolve o controle à câmera em primeira pessoa
            }

            // 2. Atualizar com deltaTime
            time.update();
            const float deltaTime = time.deltaTime();

            // Ciclo do dia: J abaixa o sol (pôr do sol, noite), K levanta.
            if (input.isKeyDown(GLFW_KEY_J)) {
                sunElevation -= config::kSunAngleSpeed * deltaTime;
            }
            if (input.isKeyDown(GLFW_KEY_K)) {
                sunElevation += config::kSunAngleSpeed * deltaTime;
            }
            sunElevation = std::clamp(sunElevation, config::kSunMinElevation, config::kSunMaxElevation);

            FrameLighting frame;
            frame.sun = computeSunLighting(sunElevation);
            frame.spotlightOn = spotlightOn;
            frame.pointLights = &scene.pointLightPositions();
            frame.projection = camera.projectionMatrix(window.aspectRatio());

            if (tourActive) {
                // Passeio: a câmera percorre a curva e olha sempre para o centro.
                tourT = std::fmod(tourT + deltaTime / config::kTourLapSeconds, 1.0f);
                frame.eyePosition = tourPath.evaluate(tourT);
                frame.eyeFront = glm::normalize(config::kTourLookAt - frame.eyePosition);
                frame.view = glm::lookAt(frame.eyePosition, config::kTourLookAt,
                                         glm::vec3(0.0f, 1.0f, 0.0f));
            } else {
                updateCamera(camera, input, scene.collisionCircles(), deltaTime);
                frame.eyePosition = camera.position();
                frame.eyeFront = camera.front();
                frame.view = camera.viewMatrix();
            }
            scene.update(deltaTime);

            // Interação: E perto de um animal ou porta na mira dispara a reação ou abre/fecha.
            InteractionTarget target;
            if (!tourActive) {
                target = scene.findInteractionTarget(camera.position(), camera.front());
            }
            if (input.wasKeyPressed(GLFW_KEY_E)) {
                if (target.animal && target.animal->interact(camera.position())) {
                    audio.play(target.animal->soundPath());
                    target.prompt.clear();
                } else if (target.door && target.door->toggle()) {
                    audio.play(target.door->soundPath());
                    target.prompt = target.door->isOpen() ? "E: fechar porta" : "E: abrir porta";
                }
            }

            // Título: FPS, modos ligados e, se houver alvo na mira, o aviso de interação.
            std::string newTitle =
                buildWindowTitle(time.fps(), tourActive, spotlightOn, wireframe, target.prompt);
            if (newTitle != title) {
                title = newTitle;
                window.setTitle(title);
            }

            // 3. Desenhar
            int fbWidth = 0;
            int fbHeight = 0;
            window.framebufferSize(fbWidth, fbHeight);

            // 3a. Passo de sombra: profundidade vista do sol, num FBO próprio.
            //     Com o sol abaixo do horizonte não há sombra, e o passo é pulado.
            frame.lightSpace = ShadowMap::computeLightSpaceMatrix(frame.sun.direction);
            frame.shadowsOn = frame.sun.shadowStrength > 0.0f;
            if (frame.shadowsOn) {
                renderShadowPass(shadowMap, scene, shadowShader, instancedShadowShader,
                                 skinnedShadowShader, frame.lightSpace, fbWidth, fbHeight);
            }

            // 3b. Cena vista pela câmera: cenário, animais e, por último, o céu.
            renderScenePass(frame, basicShader, instancedShader, skinnedShader, shadowMap, ground,
                            groundTexture, scene, skybox, wireframe);

            framesRendered++;
            if (!options.screenshotPath.empty() && framesRendered >= 3) {
                if (saveFramebufferPng(options.screenshotPath, fbWidth, fbHeight)) {
                    std::printf("Captura salva em: %s (%dx%d)\n", options.screenshotPath.c_str(),
                                fbWidth, fbHeight);
                } else {
                    std::fprintf(stderr, "Erro: não foi possível salvar a captura em %s.\n",
                                 options.screenshotPath.c_str());
                }
                window.close();
            }

            window.swapBuffers();
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Erro: %s\n", e.what());
        return 1;
    }
    return 0;
}
