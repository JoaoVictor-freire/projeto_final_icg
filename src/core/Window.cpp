#include "core/Window.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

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

    // Pede um contexto OpenGL 3.3 Core: só o pipeline com shaders,
    // sem as funções antigas como glBegin/glEnd.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    // O macOS só entrega um contexto Core se ele for "forward compatible".
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    window_ = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
    if (!window_) {
        glfwTerminate();
        throw std::runtime_error("não foi possível criar a janela com OpenGL 3.3 Core");
    }
    glfwMakeContextCurrent(window_);

    // VSync: espera a atualização do monitor antes de trocar os buffers
    // (normalmente 60 Hz), o que evita "rasgos" na imagem.
    glfwSwapInterval(1);

    // O GLAD busca o endereço de cada função do OpenGL no driver.
    int version = gladLoadGL(glfwGetProcAddress);
    if (version == 0) {
        glfwDestroyWindow(window_);
        glfwTerminate();
        throw std::runtime_error("não foi possível carregar as funções do OpenGL (GLAD)");
    }
    std::printf("OpenGL %d.%d | %s | %s\n",
                GLAD_VERSION_MAJOR(version), GLAD_VERSION_MINOR(version),
                reinterpret_cast<const char*>(glGetString(GL_RENDERER)),
                reinterpret_cast<const char*>(glGetString(GL_VERSION)));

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
