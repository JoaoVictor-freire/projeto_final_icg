#include "core/Input.h"

#include <GLFW/glfw3.h>

Input::Input(GLFWwindow* window) : window_(window) {
    // Cursor "desabilitado": fica invisível e preso na janela, e o mouse
    // pode girar a câmera sem limite, sem bater na borda da tela.
    glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Quando o sistema permite, lê o movimento "cru" do mouse, sem a
    // aceleração do sistema operacional. Deixa a câmera mais previsível.
    if (glfwRawMouseMotionSupported()) {
        glfwSetInputMode(window_, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
}

void Input::update() {
    glfwPollEvents();

    double mouseX = 0.0;
    double mouseY = 0.0;
    glfwGetCursorPos(window_, &mouseX, &mouseY);

    // Na primeira leitura ainda não há posição anterior; sem isso a câmera
    // daria um pulo no primeiro quadro.
    if (firstMouseRead_) {
        lastMouseX_ = mouseX;
        lastMouseY_ = mouseY;
        firstMouseRead_ = false;
    }

    mouseDelta_ = glm::vec2(static_cast<float>(mouseX - lastMouseX_),
                            static_cast<float>(mouseY - lastMouseY_));
    lastMouseX_ = mouseX;
    lastMouseY_ = mouseY;
}

bool Input::isKeyDown(int key) const {
    return glfwGetKey(window_, key) == GLFW_PRESS;
}
