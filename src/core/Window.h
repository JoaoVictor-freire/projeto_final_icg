#pragma once

#include <string>

struct GLFWwindow;

// Janela do programa. Cria o contexto OpenGL 3.3 Core com o GLFW
// e carrega as funções do OpenGL com o GLAD.
class Window {
public:
    // Lança std::runtime_error se não conseguir criar a janela ou o contexto.
    Window(int width, int height, const std::string& title);
    ~Window();

    // A janela é dona do GLFWwindow, então não pode ser copiada.
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // true depois que o usuário clica no X ou depois de close().
    bool shouldClose() const;
    void close();

    // Mostra na tela o quadro que acabou de ser desenhado (double buffering).
    void swapBuffers();

    void setTitle(const std::string& title);

    // Largura dividida pela altura da área de desenho, usada na projeção da câmera.
    float aspectRatio() const;

    // Tamanho da área de desenho em pixels (maior que a janela em telas Retina).
    void framebufferSize(int& width, int& height) const;

    // Ponteiro do GLFW, usado por Input para ler teclado e mouse.
    GLFWwindow* handle() const { return window_; }

private:
    GLFWwindow* window_ = nullptr;
};
