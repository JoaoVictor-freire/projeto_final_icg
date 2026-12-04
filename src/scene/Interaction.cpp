#include "scene/Interaction.h"

#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

#include <cmath>

int chooseInteractionTarget(const std::vector<glm::vec2>& positions,
                            const glm::vec2& cameraPosition, const glm::vec2& cameraForward,
                            float maxDistance, float maxAngleDegrees) {
    if (glm::length(cameraForward) < 1e-5f) {
        return -1;
    }
    glm::vec2 forward = glm::normalize(cameraForward);
    // Comparar cossenos evita calcular o ângulo: dentro do cone, o cosseno do
    // ângulo é maior que o cosseno do limite.
    float minCosine = std::cos(glm::radians(maxAngleDegrees));

    int best = -1;
    float bestDistance = maxDistance;
    for (int i = 0; i < static_cast<int>(positions.size()); i++) {
        glm::vec2 toAnimal = positions[i] - cameraPosition;
        float distance = glm::length(toAnimal);
        if (distance > bestDistance) {
            continue;  // longe demais (ou mais longe que o melhor até agora)
        }
        // Em cima do animal qualquer direção serve; senão, confere o ângulo.
        if (distance > 1e-4f && glm::dot(toAnimal / distance, forward) < minCosine) {
            continue;
        }
        best = i;
        bestDistance = distance;
    }
    return best;
}

float yawTowards(const glm::vec2& from, const glm::vec2& to) {
    glm::vec2 direction = to - from;
    // Girar o eixo +Z por um ângulo a em torno de Y dá (sen a, cos a);
    // atan2 faz a conta inversa.
    return glm::degrees(std::atan2(direction.x, direction.y));
}

float turnTowards(float current, float target, float maxStep) {
    // Diferença entre -180 e 180: o caminho mais curto para girar.
    float difference = std::fmod(target - current + 540.0f, 360.0f) - 180.0f;
    if (std::fabs(difference) <= maxStep) {
        return target;
    }
    return current + (difference > 0.0f ? maxStep : -maxStep);
}
