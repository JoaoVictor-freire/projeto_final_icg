#include "scene/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

#include "Config.h"

namespace {
const glm::vec3 kWorldUp(0.0f, 1.0f, 0.0f);
}

Camera::Camera(const glm::vec3& position, float yawDegrees, float pitchDegrees)
    : position_(position), yaw_(yawDegrees), pitch_(pitchDegrees) {
    updateVectors();
}

void Camera::rotate(const glm::vec2& mouseDelta) {
    yaw_ += mouseDelta.x * config::kMouseSensitivity;
    // No GLFW o y do mouse cresce para baixo; subir o mouse deve olhar para cima.
    pitch_ -= mouseDelta.y * config::kMouseSensitivity;

    // Mantém o yaw entre -360° e 360° para o número não crescer sem parar.
    yaw_ = std::fmod(yaw_, 360.0f);
    // Em ±90° a câmera olharia reto para cima ou para baixo e a conta do
    // lookAt deixaria de funcionar, por isso o limite.
    pitch_ = glm::clamp(pitch_, -config::kMaxPitch, config::kMaxPitch);

    updateVectors();
}

void Camera::moveOnGround(const glm::vec2& direction, float distance) {
    if (direction == glm::vec2(0.0f)) {
        return;
    }
    // Frente "achatada": a mira sem a parte vertical. Assim, olhar para cima
    // e apertar W anda para frente em vez de voar.
    glm::vec3 forward = glm::normalize(glm::vec3(front_.x, 0.0f, front_.z));

    // Normaliza para que andar na diagonal (W + D) tenha a mesma velocidade
    // que andar reto.
    glm::vec2 step = glm::normalize(direction) * distance;
    position_ += forward * step.y + right_ * step.x;
}

glm::mat4 Camera::viewMatrix() const {
    return glm::lookAt(position_, position_ + front_, kWorldUp);
}

glm::mat4 Camera::projectionMatrix(float aspectRatio) const {
    return glm::perspective(glm::radians(config::kFieldOfView), aspectRatio, config::kNearPlane,
                            config::kFarPlane);
}

void Camera::updateVectors() {
    // Converte os dois ângulos em um vetor de direção (coordenadas esféricas).
    float yaw = glm::radians(yaw_);
    float pitch = glm::radians(pitch_);
    front_ = glm::normalize(glm::vec3(std::cos(yaw) * std::cos(pitch),
                                      std::sin(pitch),
                                      std::sin(yaw) * std::cos(pitch)));
    // A direita é perpendicular à mira e ao "para cima" do mundo; fica sempre na horizontal.
    right_ = glm::normalize(glm::cross(front_, kWorldUp));
}
