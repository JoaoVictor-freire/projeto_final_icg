#pragma once

#include <memory>
#include <random>
#include <string>

#include "anim/Animator.h"
#include "scene/Entity.h"
#include "scene/Wander.h"

class SkinnedModel;

// Animal da fazenda: uma entidade com nome, som, estado e, quando o modelo
// tem esqueleto, animação (Idle, Walk e Jump conforme o estado).
class Animal : public Entity {
public:
    // Animal animado. Cada animal tem o seu Animator; o modelo e os clipes
    // são compartilhados entre os animais da mesma espécie.
    Animal(std::string name, std::string soundPath, std::shared_ptr<const SkinnedModel> model,
           const glm::vec3& position, float rotationYDegrees, float scale);

    // Animal sem animação (modelo estático ou cubo), usado quando o modelo
    // animado não pôde ser carregado.
    Animal(std::string name, std::string soundPath, std::shared_ptr<const Model> model,
           const glm::vec3& position, float rotationYDegrees, float scale);

    // Começa a reação: virar para a câmera e pular. Durante a reação, novas
    // chamadas são ignoradas (retorna false).
    bool interact(const glm::vec3& cameraPosition);

    // Avança o estado do animal (reação ou passeio autônomo) e a animação.
    void update(float deltaTime);

    // Animado: o shader deve ser o skinned.vert. Sem animação: basic.vert.
    void draw(const Shader& shader) const override;
    // Sombra: animado usa shadow_skinned.vert (com os ossos); sem animação, shadow.vert.
    void drawDepth(const Shader& shader) const override;
    bool isAnimated() const { return skinnedModel_ != nullptr; }

    const std::string& name() const { return name_; }
    const std::string& soundPath() const { return soundPath_; }
    AnimalState state() const { return state_; }

    // Centro da área de passeio (posição inicial no chão).
    const glm::vec2& home() const { return wander_.home; }
    // Muda só a posição no chão (usado para separar animais sobrepostos).
    void setPositionXZ(const glm::vec2& positionXZ) {
        position_.x = positionXZ.x;
        position_.z = positionXZ.y;
    }
    // Interrompe a caminhada atual caso o animal esbarre em uma parede ou obstáculo.
    void stopWalkingIfBlocked();

private:
    void startWandering();
    void updateReaction(float deltaTime);
    void finishReaction();
    void updateAnimation(float deltaTime);

    std::string name_;
    std::string soundPath_;
    AnimalState state_ = AnimalState::Idle;

    float groundY_;                 // altura de apoio (o y do scene.txt); o pulo parte dela
    float reactionTime_ = 0.0f;     // segundos desde o começo da reação
    float targetRotationY_ = 0.0f;  // giro que deixa o animal olhando para a câmera

    WanderState wander_;
    std::mt19937 rng_;

    // Animação (só quando o modelo animado foi carregado).
    std::shared_ptr<const SkinnedModel> skinnedModel_;
    Animator animator_;
    const AnimationClip* idleClip_ = nullptr;
    const AnimationClip* walkClip_ = nullptr;  // Idle para quem não tem Walk
    const AnimationClip* jumpClip_ = nullptr;  // nullptr: pulo feito movendo o animal em Y
    bool hasWalkClip_ = false;
    float walkCycleTime_ = 0.0f;
};
