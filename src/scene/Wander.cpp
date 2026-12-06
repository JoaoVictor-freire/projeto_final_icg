#include "scene/Wander.h"

#include <glm/geometric.hpp>
#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

#include "scene/Interaction.h"

glm::vec2 pickPointInCircle(const glm::vec2& center, float radius, float unitAngle,
                            float unitRadiusSq) {
    float angle = unitAngle * glm::two_pi<float>();
    float r = radius * std::sqrt(std::clamp(unitRadiusSq, 0.0f, 1.0f));
    return center + glm::vec2(std::cos(angle) * r, std::sin(angle) * r);
}

glm::vec2 pickRandomPointInCircle(const glm::vec2& center, float radius, std::mt19937& rng) {
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    float unitAngle = unit(rng);
    float unitRadiusSq = unit(rng);
    return pickPointInCircle(center, radius, unitAngle, unitRadiusSq);
}

float pickIdleDuration(float minSeconds, float maxSeconds, std::mt19937& rng) {
    std::uniform_real_distribution<float> distribution(minSeconds, maxSeconds);
    return distribution(rng);
}

void stepWander(AnimalState& state, glm::vec2& positionXZ, float& rotationY, WanderState& wander,
                const WanderConfig& config, float deltaTime, std::mt19937& rng) {
    if (state == AnimalState::Reacting) {
        return;
    }

    if (state == AnimalState::Idle) {
        wander.idleTimer -= deltaTime;
        if (wander.idleTimer <= 0.0f) {
            wander.target = pickRandomPointInCircle(wander.home, config.radius, rng);
            state = AnimalState::Walk;
        }
        return;
    }

    // Estado Walk: gira aos poucos para o destino e anda em linha reta até chegar.
    glm::vec2 toTarget = wander.target - positionXZ;
    float distance = glm::length(toTarget);
    if (distance <= config.arrivalDistance) {
        state = AnimalState::Idle;
        wander.idleTimer = pickIdleDuration(config.idleMinSeconds, config.idleMaxSeconds, rng);
        return;
    }

    float targetYaw = yawTowards(positionXZ, wander.target);
    rotationY = turnTowards(rotationY, targetYaw, config.turnSpeed * deltaTime);

    float step = std::min(distance, config.walkSpeed * deltaTime);
    positionXZ += (toTarget / distance) * step;

    if (distance - step <= config.arrivalDistance) {
        state = AnimalState::Idle;
        wander.idleTimer = pickIdleDuration(config.idleMinSeconds, config.idleMaxSeconds, rng);
    }
}

void separatePositions(std::vector<glm::vec2>& positions, const std::vector<float>& radii,
                       const std::vector<glm::vec2>& homes, float maxRadius) {
    const std::size_t count = std::min({positions.size(), radii.size(), homes.size()});
    for (std::size_t i = 0; i < count; ++i) {
        for (std::size_t j = i + 1; j < count; ++j) {
            glm::vec2 delta = positions[j] - positions[i];
            float dist = glm::length(delta);
            float minDist = radii[i] + radii[j];
            if (dist < minDist) {
                glm::vec2 dir = (dist > 1e-6f) ? (delta / dist) : glm::vec2(1.0f, 0.0f);
                float push = 0.5f * (minDist - dist);
                positions[i] -= dir * push;
                positions[j] += dir * push;
            }
        }
    }

    if (maxRadius >= 0.0f) {
        for (std::size_t i = 0; i < count; ++i) {
            glm::vec2 offset = positions[i] - homes[i];
            float offsetLen = glm::length(offset);
            if (offsetLen > maxRadius) {
                positions[i] = homes[i] + (offset / offsetLen) * maxRadius;
            }
        }
    }
}
