#include "core/Window.h"

#include "render/GL.h"

#include <cstdio>
#include <stdexcept>

namespace {

// Chamada pelo GLFW quando algo dá errado; só mostra a mensagem no console.
void onGlfwError(int code, const char* description) {
    std::fprintf(stderr, "Erro do GLFW (%d): %s\n", code, description);
}

// Chamada quando a janela muda de tamanho: a área de desenho acompanha.
void onFramebufferResize(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

}  // namespace

Window::Window(int width, int height, const std::string& title) {
    glfwSetErrorCallback(onGlfwError);
    if (!glfwInit()) {
        throw std::runtime_error("não foi possível iniciar o GLFW");
    }

    // Pede um contexto OpenGL 2.1 (pipeline fixo) com buffer de stencil de 8 bits
    // (usado para evitar sobreposição nas sombras planas projetadas no chão).
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);

    window_ = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("não foi possível criar a janela com OpenGL 2.1");
    }
    glfwMakeContextCurrent(window_);

    // VSync: espera a atualização do monitor antes de trocar os buffers
    // (normalmente 60 Hz), o que evita "rasgos" na imagem.
    glfwSwapInterval(1);

    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const auto* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    std::printf("OpenGL %s | %s\n",
                version ? version : "desconhecido",
                renderer ? renderer : "desconhecido");

    // Em telas de alta densidade (Retina) o framebuffer tem mais pixels que
    // o tamanho da janela, então o viewport usa o tamanho do framebuffer.
    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(window_, &fbWidth, &fbHeight);
    glViewport(0, 0, fbWidth, fbHeight);
    glfwSetFramebufferSizeCallback(window_, onFramebufferResize);
}

Window::~Window() {
    glfwDestroyWindow(window_);
    glfwTerminate();
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(window_);
}

void Window::close() {
    glfwSetWindowShouldClose(window_, GLFW_TRUE);
}

void Window::swapBuffers() {
    glfwSwapBuffers(window_);
}

void Window::setTitle(const std::string& title) {
    glfwSetWindowTitle(window_, title.c_str());
}

float Window::aspectRatio() const {
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window_, &width, &height);
    // Com a janela minimizada a altura é 0; evita a divisão por zero.
    if (height == 0) {
        return 1.0f;
    }
    return static_cast<float>(width) / static_cast<float>(height);
}

void Window::framebufferSize(int& width, int& height) const {
    glfwGetFramebufferSize(window_, &width, &height);
}
