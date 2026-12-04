#pragma once

struct GLFWwindow;

// Entrada do usuário. Nesta etapa só lê o teclado;
// o mouse entra na etapa 2, junto com a câmera.
class Input {
public:
    explicit Input(GLFWwindow* window);

    // Processa os eventos pendentes do sistema (teclas, mouse, fechar a janela).
    // Deve ser chamada uma vez por quadro, no começo do loop.
    void update();

    // true enquanto a tecla estiver pressionada. Use as constantes do GLFW,
    // por exemplo GLFW_KEY_W ou GLFW_KEY_ESCAPE.
    bool isKeyDown(int key) const;

private:
    GLFWwindow* window_;
};
