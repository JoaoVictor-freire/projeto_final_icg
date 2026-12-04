#include "scene/Collision.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>

std::vector<Circle> circlesForRectangle(const glm::vec2& min, const glm::vec2& max, float minRadius) {
    glm::vec2 size = max - min;
    glm::vec2 center = (min + max) * 0.5f;

    bool longAlongX = size.x >= size.y;
    float longSide = longAlongX ? size.x : size.y;
    float shortSide = longAlongX ? size.y : size.x;

    // O raio é metade do lado menor; o número de círculos é quantos desses
    // cabem no lado maior (pelo menos um).
    float radius = std::max(shortSide * 0.5f, minRadius);
    int count = std::max(1, static_cast<int>(std::ceil(longSide / (2.0f * radius))));

    std::vector<Circle> circles;
    for (int i = 0; i < count; i++) {
        // Distribui os centros de uma ponta à outra do lado maior.
        float offset = 0.0f;
        if (count > 1) {
            float first = -longSide * 0.5f + radius;
            float last = longSide * 0.5f - radius;
            offset = first + (last - first) * static_cast<float>(i) / static_cast<float>(count - 1);
        }
        glm::vec2 shift = longAlongX ? glm::vec2(offset, 0.0f) : glm::vec2(0.0f, offset);
        circles.push_back({center + shift, radius});
    }
    return circles;
}

glm::vec2 pushOutOfCircles(glm::vec2 position, float radius, const std::vector<Circle>& obstacles) {
    // Algumas passadas: ao sair de um círculo, o ponto pode entrar no vizinho.
    for (int pass = 0; pass < 3; pass++) {
        for (const Circle& obstacle : obstacles) {
            glm::vec2 offset = position - obstacle.center;
            float minDistance = obstacle.radius + radius;
            float distanceSquared = glm::dot(offset, offset);
            if (distanceSquared >= minDistance * minDistance) {
                continue;  // não encosta neste obstáculo
            }
            float distance = std::sqrt(distanceSquared);
            // Exatamente no centro não há direção; empurra para qualquer lado.
            glm::vec2 direction = distance > 1e-5f ? offset / distance : glm::vec2(1.0f, 0.0f);
            position = obstacle.center + direction * minDistance;
        }
    }
    return position;
}

glm::vec2 clampToTerrain(const glm::vec2& position, float radius, float terrainSize) {
    float limit = terrainSize * 0.5f - radius;
    return glm::clamp(position, glm::vec2(-limit), glm::vec2(limit));
}
