#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/mat4x4.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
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
#include "render/Skybox.h"
#include "render/Texture.h"
#include "scene/Camera.h"
#include "scene/Collision.h"
#include "scene/Scene.h"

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

// Opções da linha de comando, úteis para testar e para tirar fotos da cena:
//   --scene <arquivo>                   usa outro arquivo de cena
//   --camera <x> <y> <z> <yaw> <pitch>  posição e direção iniciais da câmera
struct Options {
    std::string sceneFile = projectPath(config::kSceneFile);
    glm::vec3 cameraPosition = config::kCameraStart;
    float cameraYaw = config::kCameraStartYaw;
    float cameraPitch = 0.0f;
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
        } else {
            std::fprintf(stderr, "Aviso: opção desconhecida ou incompleta: %s\n", arg.c_str());
        }
    }
    return options;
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
        // Animais animados: mesmo fragment shader, vertex shader com ossos (etapa 9).
        Shader skinnedShader(projectPath("shaders/skinned.vert"), projectPath("shaders/basic.frag"));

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

        // Carrega o som de cada animal uma vez, antes de começar.
        AudioSystem audio;
        for (const auto& animal : scene.animals()) {
            audio.load(animal->soundPath());
        }

        Skybox skybox(projectPath(config::kSkyTexture));

        Camera camera(options.cameraPosition, options.cameraYaw, options.cameraPitch);
        std::string title;  // título atual da janela, para só trocar quando mudar

        // Loop principal: cada volta desenha um quadro.
        while (!window.shouldClose()) {
            // 1. Ler a entrada
            input.update();
            if (input.isKeyDown(GLFW_KEY_ESCAPE)) {
                window.close();
            }

            // 2. Atualizar com deltaTime
            time.update();
            updateCamera(camera, input, scene.collisionCircles(), time.deltaTime());
            scene.update(time.deltaTime());

            // Interação: E perto de um animal na mira faz ele reagir e tocar o som.
            Animal* target = scene.findInteractionTarget(camera.position(), camera.front());
            if (target && input.wasKeyPressed(GLFW_KEY_E) && target->interact(camera.position())) {
                audio.play(target->soundPath());
            }

            // Título: FPS e, se der para interagir com um animal, o aviso.
            std::string newTitle = std::string(config::kWindowTitle) + " | " +
                                   std::to_string(time.fps()) + " FPS";
            if (target && target->state() != AnimalState::Reacting) {
                newTitle += " | E: interagir com " + target->name();
            }
            if (newTitle != title) {
                title = newTitle;
                window.setTitle(title);
            }

            // 3. Desenhar: cenário, animais e, por último, o céu
            glClearColor(config::kSkyColor.r, config::kSkyColor.g, config::kSkyColor.b, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glm::mat4 view = camera.viewMatrix();
            glm::mat4 projection = camera.projectionMatrix(window.aspectRatio());

            // Câmera e luz são iguais para os dois shaders.
            for (const Shader* shader : {&basicShader, &skinnedShader}) {
                shader->use();
                shader->setMat4("uView", view);
                shader->setMat4("uProjection", projection);
                shader->setInt("uTexture", 0);

                // Luz do sol e luz ambiente (iguais para todos os objetos)
                shader->setVec3("uSunDirection", config::kSunDirection);
                shader->setVec3("uSunColor", config::kSunColor);
                shader->setVec3("uSkyAmbient", config::kSkyAmbient);
                shader->setVec3("uGroundAmbient", config::kGroundAmbient);
                shader->setFloat("uShininess", config::kShininess);
                shader->setFloat("uSpecularStrength", config::kSpecularStrength);
                shader->setVec3("uCameraPosition", camera.position());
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
            scene.draw(basicShader, skinnedShader);

            // O céu vai por último: só aparece onde nada foi desenhado.
            skybox.draw(view, projection);

            window.swapBuffers();
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Erro: %s\n", e.what());
        return 1;
    }
    return 0;
}
