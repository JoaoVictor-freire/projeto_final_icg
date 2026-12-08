#include "scene/Animal.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>
#include <utility>

#include "Config.h"
#include "render/Shader.h"
#include "render/SkinnedModel.h"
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

Animal::Animal(std::string name, std::string soundPath, std::shared_ptr<const SkinnedModel> model,
               const glm::vec3& position, float rotationYDegrees, float scale)
    : Entity(model->boundsMin(), model->boundsMax(), position, rotationYDegrees, scale),
      name_(std::move(name)),
      soundPath_(std::move(soundPath)),
      groundY_(position.y),
      skinnedModel_(std::move(model)),
      animator_(&skinnedModel_->animation()) {
    idleClip_ = skinnedModel_->findClip("Idle");
    walkClip_ = skinnedModel_->findClip("Walk");
    hasWalkClip_ = (walkClip_ != nullptr);
    if (!walkClip_) {
        walkClip_ = idleClip_;  // porco, ovelha e lhama não têm animação de andar
    }
    jumpClip_ = skinnedModel_->findClip("Jump");
    startWandering();

    // Começa a Idle num instante sorteado, para animais da mesma espécie não
    // se moverem em sincronia.
    animator_.playClip(idleClip_);
    animator_.update(std::uniform_real_distribution<float>(0.0f, 10.0f)(rng_));
}

Animal::Animal(std::string name, std::string soundPath, std::shared_ptr<const Model> model,
               const glm::vec3& position, float rotationYDegrees, float scale)
    : Entity(std::move(model), position, rotationYDegrees, scale),
      name_(std::move(name)),
      soundPath_(std::move(soundPath)),
      groundY_(position.y) {
    startWandering();
}

void Animal::startWandering() {
    wander_.home = glm::vec2(position_.x, position_.z);
    wander_.target = wander_.home;
    rng_.seed(seedForAnimal(name_, position_));
    // Primeira pausa mais curta para alguns animais já começarem a andar logo após abrir.
    wander_.idleTimer = pickIdleDuration(0.5f, config::kAnimalIdleMaxSeconds, rng_);
}

bool Animal::interact(const glm::vec3& cameraPosition) {
    if (state_ == AnimalState::Reacting) {
        return false;  // ignora novo E enquanto ainda está reagindo
    }
    state_ = AnimalState::Reacting;
    reactionTime_ = 0.0f;
    rollZ_ = 0.0f;
    walkCycleTime_ = 0.0f;
    targetRotationY_ = yawTowards(glm::vec2(position_.x, position_.z),
                                  glm::vec2(cameraPosition.x, cameraPosition.z));
    return true;
}

void Animal::update(float deltaTime) {
    if (state_ == AnimalState::Reacting) {
        updateReaction(deltaTime);
    } else {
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

    if (state_ == AnimalState::Walk && !hasWalkClip_) {
        walkCycleTime_ += deltaTime;
        position_.y = groundY_ + 0.07f * std::fabs(std::sin(walkCycleTime_ * 8.0f));
        rollZ_ = 4.0f * std::sin(walkCycleTime_ * 8.0f);
    } else {
        if (state_ != AnimalState::Reacting || jumpClip_ != nullptr) {
            position_.y = groundY_;
        }
        rollZ_ *= std::max(0.0f, 1.0f - 10.0f * deltaTime);
    }

    updateAnimation(deltaTime);
}

void Animal::updateReaction(float deltaTime) {
    reactionTime_ += deltaTime;

    // Vira para a câmera aos poucos, no máximo kAnimalTurnSpeed graus por segundo.
    rotationY_ = turnTowards(rotationY_, targetRotationY_, config::kAnimalTurnSpeed * deltaTime);

    if (jumpClip_) {
        // O clipe Jump já tem o pulo (o corpo sobe e desce); mover o animal
        // em Y também faria um pulo duplo. A reação dura uma volta do clipe.
        if (animator_.currentClip() == jumpClip_ && animator_.finished()) {
            finishReaction();
        }
        return;
    }

    float progress = reactionTime_ / config::kReactionDuration;  // de 0 a 1
    if (progress >= 1.0f) {
        finishReaction();
        return;
    }
    // Sem animação: pulos feitos movendo o animal. |sen| desenha arcos que
    // começam e terminam no chão; com kReactionHops arcos ao longo da reação.
    float hop = std::fabs(std::sin(progress * config::kReactionHops * glm::pi<float>()));
    position_.y = groundY_ + config::kJumpHeight * hop;
}

void Animal::finishReaction() {
    state_ = AnimalState::Idle;
    position_.y = groundY_;
    rollZ_ = 0.0f;
    walkCycleTime_ = 0.0f;
    wander_.idleTimer =
        pickIdleDuration(config::kAnimalIdleMinSeconds, config::kAnimalIdleMaxSeconds, rng_);
}

void Animal::stopWalkingIfBlocked() {
    if (state_ == AnimalState::Walk) {
        state_ = AnimalState::Idle;
        wander_.idleTimer =
            pickIdleDuration(config::kAnimalIdleMinSeconds, config::kAnimalIdleMaxSeconds, rng_);
    }
}

void Animal::updateAnimation(float deltaTime) {
    if (!isAnimated()) {
        return;
    }
    const AnimationClip* wanted = idleClip_;
    if (state_ == AnimalState::Walk) {
        wanted = walkClip_;
    } else if (state_ == AnimalState::Reacting && jumpClip_) {
        wanted = jumpClip_;
    }
    // Troca de clipe só quando o estado muda; o Jump toca uma vez, o resto repete.
    if (wanted != animator_.currentClip()) {
        animator_.playClip(wanted, wanted != jumpClip_);
    }
    animator_.update(deltaTime);
}

void Animal::draw(const Shader& shader) const {
    if (!isAnimated()) {
        Entity::draw(shader);
        return;
    }
    setTransformUniforms(shader);
    shader.setMat4Array("uBoneMatrices", animator_.finalBoneMatrices());
    skinnedModel_->draw(shader);
}

void Animal::drawDepth(const Shader& shader) const {
    if (!isAnimated()) {
        Entity::drawDepth(shader);
        return;
    }
    shader.setMat4("uModel", modelMatrix());
    shader.setMat4Array("uBoneMatrices", animator_.finalBoneMatrices());
    skinnedModel_->drawGeometry();
}
