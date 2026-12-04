#include "scene/Animal.h"

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <utility>

#include "Config.h"
#include "scene/Interaction.h"

Animal::Animal(std::string name, std::string soundPath, std::shared_ptr<const Model> model,
               const glm::vec3& position, float rotationYDegrees, float scale)
    : Entity(std::move(model), position, rotationYDegrees, scale),
      name_(std::move(name)),
      soundPath_(std::move(soundPath)),
      groundY_(position.y) {}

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
    if (state_ != AnimalState::Reacting) {
        return;
    }
    reactionTime_ += deltaTime;

    // Vira para a câmera aos poucos, no máximo kAnimalTurnSpeed graus por segundo.
    rotationY_ = turnTowards(rotationY_, targetRotationY_, config::kAnimalTurnSpeed * deltaTime);

    float progress = reactionTime_ / config::kReactionDuration;  // de 0 a 1
    if (progress >= 1.0f) {
        state_ = AnimalState::Idle;
        position_.y = groundY_;
        return;
    }
    // Pulos: |sen| desenha arcos que começam e terminam no chão; com
    // kReactionHops arcos ao longo da reação.
    float hop = std::fabs(std::sin(progress * config::kReactionHops * glm::pi<float>()));
    position_.y = groundY_ + config::kJumpHeight * hop;
}
