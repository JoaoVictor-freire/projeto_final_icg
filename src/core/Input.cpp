#include "core/Input.h"

#include <GLFW/glfw3.h>

Input::Input(GLFWwindow* window) : window_(window) {}

void Input::update() {
    glfwPollEvents();
}

bool Input::isKeyDown(int key) const {
    return glfwGetKey(window_, key) == GLFW_PRESS;
}
