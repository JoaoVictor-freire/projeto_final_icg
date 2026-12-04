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

    // Guarda o estado de todas as teclas: o do quadro anterior e o de agora.
    // Comparando os dois dá para saber em que quadro uma tecla foi apertada.
    previousKeysDown_ = keysDown_;
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; key++) {
        keysDown_[key] = glfwGetKey(window_, key) == GLFW_PRESS;
    }

    double mouseX = 0.0;
    double mouseY = 0.0;
    glfwGetCursorPos(window_, &mouseX, &mouseY);

    // O mouse só gira a câmera quando a janela tem o foco desde o quadro
    // anterior. No quadro em que o foco chega (inclusive o primeiro), o GLFW
    // recentraliza o cursor; esse salto não pode virar giro da câmera.
    bool hasFocus = glfwGetWindowAttrib(window_, GLFW_FOCUSED) == GLFW_TRUE;
    if (hasFocus && hadFocus_) {
        mouseDelta_ = glm::vec2(static_cast<float>(mouseX - lastMouseX_),
                                static_cast<float>(mouseY - lastMouseY_));
    } else {
        mouseDelta_ = glm::vec2(0.0f);
    }
    hadFocus_ = hasFocus;
    lastMouseX_ = mouseX;
    lastMouseY_ = mouseY;
}

bool Input::isKeyDown(int key) const {
    return keysDown_[key];
}

bool Input::wasKeyPressed(int key) const {
    return keysDown_[key] && !previousKeysDown_[key];
}
