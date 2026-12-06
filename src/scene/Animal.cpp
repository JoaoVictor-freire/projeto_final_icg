#include "scene/Animal.h"

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <cstdint>
#include <utility>

#include "Config.h"
#include "scene/Interaction.h"

namespace {

// Gera uma semente diferente e determinística para cada animal a partir do
// nome e da posição inicial, evitando que todos andem sincronizados.
std::uint32_t seedForAnimal(const std::string& name, const glm::vec3& position) {
    std::uint32_t hash = 2166136261u;  // FNV-1a
    auto mix = [&](std::uint32_t value) {
        hash ^= value;
        hash *= 16777619u;
    };
    for (unsigned char c : name) {
        mix(c);
    }
    mix(static_cast<std::uint32_t>(std::lround(position.x * 100.0f)));
    mix(static_cast<std::uint32_t>(std::lround(position.z * 100.0f)));
    return hash;
}

}  // namespace

Animal::Animal(std::string name, std::string soundPath, std::shared_ptr<const Model> model,
               const glm::vec3& position, float rotationYDegrees, float scale)
    : Entity(std::move(model), position, rotationYDegrees, scale),
      name_(std::move(name)),
      soundPath_(std::move(soundPath)),
      groundY_(position.y) {
    wander_.home = glm::vec2(position.x, position.z);
    wander_.target = wander_.home;
    rng_.seed(seedForAnimal(name_, position));
    // Primeira pausa mais curta para alguns animais já começarem a andar logo após abrir.
    wander_.idleTimer = pickIdleDuration(0.5f, config::kAnimalIdleMaxSeconds, rng_);
}

bool Animal::interact(const glm::vec3& cameraPosition) {
    if (state_ == AnimalState::Reacting) {
        return false;  // ignora novo E enquanto ainda está reagindo
    }
    state_ = AnimalState::Reacting;
    reactionTime_ = 0.0f;
    targetRotationY_ = yawTowards(glm::vec2(position_.x, position_.z),
                                  glm::vec2(cameraPosition.x, cameraPosition.z));
    return true;
}

void Animal::update(float deltaTime) {
    if (state_ == AnimalState::Reacting) {
        reactionTime_ += deltaTime;

        // Vira para a câmera aos poucos, no máximo kAnimalTurnSpeed graus por segundo.
        rotationY_ = turnTowards(rotationY_, targetRotationY_, config::kAnimalTurnSpeed * deltaTime);

        float progress = reactionTime_ / config::kReactionDuration;  // de 0 a 1
        if (progress >= 1.0f) {
            state_ = AnimalState::Idle;
            position_.y = groundY_;
            wander_.idleTimer =
                pickIdleDuration(config::kAnimalIdleMinSeconds, config::kAnimalIdleMaxSeconds, rng_);
            return;
        }
        // Pulos: |sen| desenha arcos que começam e terminam no chão; com
        // kReactionHops arcos ao longo da reação.
        float hop = std::fabs(std::sin(progress * config::kReactionHops * glm::pi<float>()));
        position_.y = groundY_ + config::kJumpHeight * hop;
        return;
    }

    const WanderConfig wanderConfig{
        config::kAnimalWanderRadius,
        config::kAnimalWalkSpeed,
        config::kAnimalTurnSpeed,
        config::kAnimalIdleMinSeconds,
        config::kAnimalIdleMaxSeconds,
        config::kAnimalArrivalDistance,
    };
    glm::vec2 posXZ(position_.x, position_.z);
    stepWander(state_, posXZ, rotationY_, wander_, wanderConfig, deltaTime, rng_);
    position_.x = posXZ.x;
    position_.z = posXZ.y;
}
