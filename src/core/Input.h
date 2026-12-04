#pragma once

#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>

#include <array>

// Entrada do usuário: teclado e mouse.
class Input {
public:
    // Esconde o cursor e o prende na janela, como em jogos em primeira pessoa.
    explicit Input(GLFWwindow* window);

    // Processa os eventos pendentes do sistema (teclas, mouse, fechar a janela)
    // e calcula quanto o mouse andou. Chamar uma vez por quadro, no começo do loop.
    void update();

    // true enquanto a tecla estiver pressionada. Use as constantes do GLFW,
    // por exemplo GLFW_KEY_W ou GLFW_KEY_ESCAPE.
    bool isKeyDown(int key) const;

    // true só no quadro em que a tecla começou a ser pressionada. Serve para
    // ações que acontecem uma vez por toque, como o E da interação.
    bool wasKeyPressed(int key) const;

    // Quanto o mouse andou desde o quadro anterior, em pixels
    // (x cresce para a direita, y cresce para baixo).
    glm::vec2 mouseDelta() const { return mouseDelta_; }

private:
    GLFWwindow* window_;

    // Estado de cada tecla neste quadro e no anterior (índice = código GLFW).
    std::array<bool, GLFW_KEY_LAST + 1> keysDown_{};
    std::array<bool, GLFW_KEY_LAST + 1> previousKeysDown_{};

    double lastMouseX_ = 0.0;
    double lastMouseY_ = 0.0;
    bool hadFocus_ = false;  // se a janela tinha o foco no quadro anterior
    glm::vec2 mouseDelta_{0.0f};
};
