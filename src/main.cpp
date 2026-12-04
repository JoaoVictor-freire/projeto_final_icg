#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <exception>
#include <string>

#include "Config.h"
#include "core/Input.h"
#include "core/Time.h"
#include "core/Window.h"

int main() {
    try {
        Window window(config::kWindowWidth, config::kWindowHeight, config::kWindowTitle);
        Input input(window.handle());
        Time time;

        // Loop principal: cada volta desenha um quadro.
        while (!window.shouldClose()) {
            // 1. Ler a entrada
            input.update();
            if (input.isKeyDown(GLFW_KEY_ESCAPE)) {
                window.close();
            }

            // 2. Atualizar com deltaTime (câmera, animais etc. nas próximas etapas)
            time.update();
            if (time.fpsUpdated()) {
                window.setTitle(std::string(config::kWindowTitle) + " | " +
                                std::to_string(time.fps()) + " FPS");
            }

            // 3. Desenhar: por enquanto só limpa a tela com a cor do céu
            glClearColor(config::kSkyColor[0], config::kSkyColor[1], config::kSkyColor[2], 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            window.swapBuffers();
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "Erro: %s\n", e.what());
        return 1;
    }
    return 0;
}
