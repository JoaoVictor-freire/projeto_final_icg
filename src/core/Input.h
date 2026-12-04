#pragma once

#include <glm/vec2.hpp>

struct GLFWwindow;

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

    // Quanto o mouse andou desde o quadro anterior, em pixels
    // (x cresce para a direita, y cresce para baixo).
    glm::vec2 mouseDelta() const { return mouseDelta_; }

private:
    GLFWwindow* window_;

    double lastMouseX_ = 0.0;
    double lastMouseY_ = 0.0;
    bool hadFocus_ = false;  // se a janela tinha o foco no quadro anterior
    glm::vec2 mouseDelta_{0.0f};
};
