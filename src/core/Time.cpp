#include "core/Time.h"

#include <GLFW/glfw3.h>

#include <algorithm>

#include "Config.h"

Time::Time() : lastTime_(glfwGetTime()) {}

void Time::update() {
    // glfwGetTime() devolve os segundos desde que o GLFW foi iniciado.
    double now = glfwGetTime();
    double elapsed = now - lastTime_;
    lastTime_ = now;

    deltaTime_ = std::min(static_cast<float>(elapsed), config::kMaxDeltaTime);

    // Conta os quadros e, a cada segundo, guarda o total como FPS.
    fpsUpdated_ = false;
    frameCount_++;
    fpsTimer_ += elapsed;
    if (fpsTimer_ >= 1.0) {
        fps_ = frameCount_;
        frameCount_ = 0;
        fpsTimer_ -= 1.0;
        fpsUpdated_ = true;
    }
}
