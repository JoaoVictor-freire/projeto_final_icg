#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

// Câmera em primeira pessoa. A direção da mira vem de dois ângulos:
// yaw (girar para os lados, em torno do eixo Y) e pitch (olhar para cima e para baixo).
class Camera {
public:
    Camera(const glm::vec3& position, float yawDegrees, float pitchDegrees);

    // Gira a câmera com o deslocamento do mouse, em pixels.
    void rotate(const glm::vec2& mouseDelta);

    // Anda no plano XZ, sem mudar a altura. direction.x: direita (+) ou
    // esquerda (-); direction.y: frente (+) ou trás (-). distance: unidades a andar.
    void moveOnGround(const glm::vec2& direction, float distance);

    // Matriz de visão: leva o mundo para o ponto de vista da câmera.
    glm::mat4 viewMatrix() const;

    // Matriz de projeção em perspectiva: o que está longe fica menor.
    glm::mat4 projectionMatrix(float aspectRatio) const;

    const glm::vec3& position() const { return position_; }
    void setPosition(const glm::vec3& position) { position_ = position; }
    const glm::vec3& front() const { return front_; }

private:
    // Recalcula front_ e right_ a partir de yaw_ e pitch_.
    void updateVectors();

    glm::vec3 position_;
    float yaw_;
    float pitch_;
    glm::vec3 front_{0.0f, 0.0f, -1.0f};  // para onde a câmera olha
    glm::vec3 right_{1.0f, 0.0f, 0.0f};   // lado direito da câmera
};
