#include "render/GL.h"

#include <glm/common.hpp>
#include <glm/exponential.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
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
#include <string>
#include <vector>

#include "Config.h"
#include "audio/AudioSystem.h"
#include "core/Input.h"
#include "core/Paths.h"
#include "core/Time.h"
#include "core/Window.h"
#include "render/Mesh.h"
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

// Dados compartilhados por todos os objetos no quadro: câmera, sol, lanterna,
// luzes pontuais e neblina.
struct FrameLighting {
    glm::mat4 view;
    glm::mat4 projection;
    glm::vec3 eyePosition;
    glm::vec3 eyeFront;
    SunLighting sun;
    bool spotlightOn;
    const std::vector<glm::vec3>* pointLights = nullptr;
};

// Converte uma cor linear (do Config ou DayCycle) para o espaço exibido na tela.
glm::vec3 toDisplayColor(const glm::vec3& linear) {
    return glm::pow(glm::max(linear, glm::vec3(0.0f)), glm::vec3(1.0f / 2.2f));
}

// Matriz que projeta a geometria da cena sobre o plano do chão (y = 0) na
// direção da luz solar, produzindo sombras planas no pipeline fixo.
glm::mat4 computePlanarShadowMatrix(const glm::vec3& sunDirection) {
    float ly = std::max(sunDirection.y, 0.08f);
    glm::mat4 shadow(1.0f);
    shadow[1][0] = -sunDirection.x / ly;
    shadow[1][1] = 0.0f;
    shadow[1][2] = -sunDirection.z / ly;
    return shadow;
}

// Configura iluminação e neblina do pipeline fixo. Espera que GL_MODELVIEW já
// contenha frame.view para que as posições das luzes sejam transformadas para o
// espaço da câmera.
void setupFixedLightingAndFog(const FrameLighting& frame) {
    glEnable(GL_LIGHTING);

    // Luz ambiente global (média entre céu e chão).
    glm::vec3 linearAmbient = 0.5f * (frame.sun.skyAmbient + frame.sun.groundAmbient);
    glm::vec3 displayAmbient = toDisplayColor(linearAmbient);
    float globalAmbient[4] = {displayAmbient.r, displayAmbient.g, displayAmbient.b, 1.0f};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmbient);

    float zeroColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};

    // Sol (GL_LIGHT0): luz direcional (w = 0).
    glEnable(GL_LIGHT0);
    glm::vec3 displaySun =
        glm::clamp(toDisplayColor(linearAmbient + frame.sun.sunColor) - displayAmbient,
                   glm::vec3(0.0f), glm::vec3(1.0f));
    float sunPos[4] = {frame.sun.direction.x, frame.sun.direction.y, frame.sun.direction.z, 0.0f};
    float sunColor[4] = {displaySun.r, displaySun.g, displaySun.b, 1.0f};
    glLightfv(GL_LIGHT0, GL_POSITION, sunPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, zeroColor);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, sunColor);
    glLightfv(GL_LIGHT0, GL_SPECULAR, sunColor);

    // Lanterna (GL_LIGHT1): holofote preso à câmera.
    if (frame.spotlightOn) {
        glEnable(GL_LIGHT1);
        float spotPos[4] = {frame.eyePosition.x, frame.eyePosition.y, frame.eyePosition.z, 1.0f};
        float spotDir[3] = {frame.eyeFront.x, frame.eyeFront.y, frame.eyeFront.z};
        glm::vec3 spotRgb = toDisplayColor(config::kSpotColor) * 3.0f;
        float spotColor[4] = {spotRgb.r, spotRgb.g, spotRgb.b, 1.0f};
        glLightfv(GL_LIGHT1, GL_POSITION, spotPos);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spotDir);
        glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, config::kSpotOuterAngle);
        glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 24.0f);
        glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 1.0f);
        glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.07f);
        glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.017f);
        glLightfv(GL_LIGHT1, GL_AMBIENT, zeroColor);
        glLightfv(GL_LIGHT1, GL_DIFFUSE, spotColor);
        glLightfv(GL_LIGHT1, GL_SPECULAR, spotColor);
    } else {
        glDisable(GL_LIGHT1);
    }

    // Luzes pontuais internas dos lampiões (GL_LIGHT2 .. GL_LIGHT5).
    int pointCount = frame.pointLights
                         ? std::min(static_cast<int>(frame.pointLights->size()),
                                    config::kMaxPointLights)
                         : 0;
    glm::vec3 pointRgb = toDisplayColor(config::kPointLightColor) * 2.2f;
    float pointColor[4] = {pointRgb.r, pointRgb.g, pointRgb.b, 1.0f};
    for (int i = 0; i < config::kMaxPointLights; i++) {
        GLenum lightId = static_cast<GLenum>(GL_LIGHT2 + i);
        if (i < pointCount) {
            const glm::vec3& pos = (*frame.pointLights)[static_cast<std::size_t>(i)];
            float lightPos[4] = {pos.x, pos.y, pos.z, 1.0f};
            glEnable(lightId);
            glLightfv(lightId, GL_POSITION, lightPos);
            glLightfv(lightId, GL_AMBIENT, zeroColor);
            glLightfv(lightId, GL_DIFFUSE, pointColor);
            glLightfv(lightId, GL_SPECULAR, pointColor);
            glLightf(lightId, GL_CONSTANT_ATTENUATION, 1.0f);
            glLightf(lightId, GL_LINEAR_ATTENUATION, 0.28f);
            glLightf(lightId, GL_QUADRATIC_ATTENUATION, 0.32f);
            glLightf(lightId, GL_SPOT_CUTOFF, 180.0f);
        } else {
            glDisable(lightId);
        }
    }

    // Neblina linear (Aula 11).
    glm::vec3 fogRgb = toDisplayColor(frame.sun.fogColor);
    float fogColor[4] = {fogRgb.r, fogRgb.g, fogRgb.b, 1.0f};
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogf(GL_FOG_START, config::kFogStart);
    glFogf(GL_FOG_END, config::kFogEnd);
    glFogfv(GL_FOG_COLOR, fogColor);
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

void renderScenePass(const FrameLighting& frame, const Mesh& ground, const Texture& groundTexture,
                     const Scene& scene, const Skybox& skybox, bool wireframe) {
    // O fundo usa a cor da neblina (só aparece se o céu não carregar).
    glm::vec3 clearColor = toDisplayColor(frame.sun.fogColor);
    glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    // Céu desenhado primeiro, sem escrita no buffer de profundidade.
    skybox.draw(frame.view, frame.projection, frame.sun.skyTint);

    // Matrizes de câmera e iluminação do pipeline fixo.
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(glm::value_ptr(frame.projection));
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(glm::value_ptr(frame.view));
    setupFixedLightingAndFog(frame);

    // Wireframe: rasteriza só as arestas dos triângulos.
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }

    // Chão: grama é fosca (sem brilho). Marca stencil = 1 para que as sombras
    // planas sejam desenhadas apenas sobre o terreno.
    const float noSpecular[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glEnable(GL_TEXTURE_2D);
    groundTexture.bind();
    ground.draw();
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_STENCIL_TEST);

    // Sombras planas projetadas sobre o chão. O stencil impede que sombras
    // sobrepostas escureçam o mesmo pixel duas vezes.
    if (frame.sun.shadowStrength > 0.0f && !wireframe) {
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_EQUAL, 1, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glDepthMask(GL_FALSE);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-2.0f, -2.0f);

        float shadowAlpha = 0.42f * frame.sun.shadowStrength;
        glColor4f(0.0f, 0.0f, 0.0f, shadowAlpha);
        glPushMatrix();
        glMultMatrixf(glm::value_ptr(computePlanarShadowMatrix(frame.sun.direction)));
        scene.drawGeometry();
        glPopMatrix();

        glDisable(GL_POLYGON_OFFSET_FILL);
        glDepthMask(GL_TRUE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDisable(GL_BLEND);
        glDisable(GL_STENCIL_TEST);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glEnable(GL_LIGHTING);
    }

    // Construções, cercas, plantas e animais do scene.txt
    const float sceneSpecular[4] = {config::kSpecularStrength, config::kSpecularStrength,
                                    config::kSpecularStrength, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, sceneSpecular);
    scene.draw();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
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

        // Estado base do pipeline fixo: renormaliza normais escaladas, usa cor por
        // vértice como ambiente/difusa e separa o brilho especular da textura.
        glEnable(GL_NORMALIZE);
        glEnable(GL_COLOR_MATERIAL);
        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
        glLightModeli(GL_LIGHT_MODEL_COLOR_CONTROL, GL_SEPARATE_SPECULAR_COLOR);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, config::kShininess);

        Mesh ground = Mesh::createGridPlane(config::kTerrainSize, config::kGroundTextureTile,
                                            config::kGroundGridDivisions);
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
            glViewport(0, 0, fbWidth, fbHeight);

            renderScenePass(frame, ground, groundTexture, scene, skybox, wireframe);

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
