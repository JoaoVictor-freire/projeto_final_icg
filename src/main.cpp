#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>

#include <algorithm>
#include <cstdio>
#include <exception>
#include <string>

#include "Config.h"
#include "core/Input.h"
#include "core/Paths.h"
#include "core/Time.h"
#include "core/Window.h"
#include "render/Mesh.h"
#include "render/Model.h"
#include "render/Shader.h"
#include "render/Texture.h"
#include "scene/Camera.h"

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

// Matriz que coloca o modelo de teste na frente da câmera: apoiado no chão e
// com a maior dimensão igual a kTestModelSize. Os arquivos vêm em escalas
// muito diferentes (um FBX pode ser 100 vezes maior que um GLB), e o ajuste
// garante que o modelo apareça. Na etapa 4 a escala virá do scene.txt.
glm::mat4 testModelMatrix(const Model& model) {
    glm::vec3 size = model.boundsMax() - model.boundsMin();
    float largest = std::max({size.x, size.y, size.z});
    float scale = largest > 0.0f ? config::kTestModelSize / largest : 1.0f;

    // Centro da base do modelo: é esse ponto que fica sobre a posição escolhida.
    glm::vec3 baseCenter((model.boundsMin().x + model.boundsMax().x) / 2.0f, model.boundsMin().y,
                         (model.boundsMin().z + model.boundsMax().z) / 2.0f);

    // As transformações valem da última para a primeira: leva o centro da base
    // até a origem, aplica a escala e move para a posição final.
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), config::kTestModelPosition);
    matrix = glm::scale(matrix, glm::vec3(scale));
    matrix = glm::translate(matrix, -baseCenter);
    return matrix;
}

}  // namespace

int main(int argc, char** argv) {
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

        // Etapa 3: um modelo de teste. O caminho pode vir da linha de comando.
        std::string testModelPath = argc > 1 ? argv[1] : projectPath(config::kTestModel);
        Model testModel(testModelPath);
        glm::mat4 testModelTransform = testModelMatrix(testModel);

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

            // 3. Desenhar
            glClearColor(config::kSkyColor.r, config::kSkyColor.g, config::kSkyColor.b, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            basicShader.use();
            basicShader.setMat4("uView", camera.viewMatrix());
            basicShader.setMat4("uProjection", camera.projectionMatrix(window.aspectRatio()));

            // Chão: já está na posição certa, então a matriz do modelo é a identidade.
            basicShader.setMat4("uModel", glm::mat4(1.0f));
            basicShader.setVec3("uMaterialColor", glm::vec3(1.0f));
            basicShader.setInt("uUseTexture", 1);
            basicShader.setInt("uTexture", 0);
            groundTexture.bind(0);
            ground.draw();

            // Modelo de teste: a cor e a textura vêm do material de cada parte.
            basicShader.setMat4("uModel", testModelTransform);
            testModel.draw(basicShader);

            window.swapBuffers();
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Erro: %s\n", e.what());
        return 1;
    }
    return 0;
}
