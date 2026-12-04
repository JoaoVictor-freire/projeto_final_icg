#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/mat4x4.hpp>

#include <cstdio>
#include <exception>
#include <string>

#include "Config.h"
#include "core/Input.h"
#include "core/Paths.h"
#include "core/Time.h"
#include "core/Window.h"
#include "render/Mesh.h"
#include "render/Shader.h"
#include "render/Skybox.h"
#include "render/Texture.h"
#include "scene/Camera.h"
#include "scene/Scene.h"

namespace {

// Lê o mouse e as teclas WASD/Shift e move a câmera.
void updateCamera(Camera& camera, const Input& input, float deltaTime) {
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
    camera.moveOnGround(direction, speed * deltaTime);
}

}  // namespace

int main() {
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
        scene.load(projectPath(config::kSceneFile));

        Skybox skybox(projectPath(config::kSkyTexture));

        Camera camera(config::kCameraStart, config::kCameraStartYaw, 0.0f);

        // Loop principal: cada volta desenha um quadro.
        while (!window.shouldClose()) {
            // 1. Ler a entrada
            input.update();
            if (input.isKeyDown(GLFW_KEY_ESCAPE)) {
                window.close();
            }

            // 2. Atualizar com deltaTime
            time.update();
            updateCamera(camera, input, time.deltaTime());
            if (time.fpsUpdated()) {
                window.setTitle(std::string(config::kWindowTitle) + " | " +
                                std::to_string(time.fps()) + " FPS");
            }

            // 3. Desenhar: cenário, animais e, por último, o céu
            glClearColor(config::kSkyColor.r, config::kSkyColor.g, config::kSkyColor.b, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            glm::mat4 view = camera.viewMatrix();
            glm::mat4 projection = camera.projectionMatrix(window.aspectRatio());

            basicShader.use();
            basicShader.setMat4("uView", view);
            basicShader.setMat4("uProjection", projection);
            basicShader.setInt("uTexture", 0);

            // Chão: já está na posição certa, então a matriz do modelo é a identidade.
            basicShader.setMat4("uModel", glm::mat4(1.0f));
            basicShader.setVec3("uMaterialColor", glm::vec3(1.0f));
            basicShader.setInt("uUseTexture", 1);
            groundTexture.bind(0);
            ground.draw();

            // Construções, cercas, plantas e animais do scene.txt
            scene.draw(basicShader);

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
