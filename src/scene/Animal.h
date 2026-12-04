#pragma once

#include <string>

#include "scene/Entity.h"

enum class AnimalState {
    Idle,      // parado
    Walk,      // andando (passeio, etapa 8)
    Reacting,  // reagindo à interação: vira para a câmera e pula
};

// Animal da fazenda: uma entidade com nome, som e estado.
class Animal : public Entity {
public:
    Animal(std::string name, std::string soundPath, std::shared_ptr<const Model> model,
           const glm::vec3& position, float rotationYDegrees, float scale);

    // Começa a reação: virar para a câmera e pular por kReactionDuration
    // segundos. Durante a reação, novas chamadas são ignoradas (retorna false).
    bool interact(const glm::vec3& cameraPosition);

    // Avança o estado do animal (giro e pulos da reação).
    void update(float deltaTime);

    const std::string& name() const { return name_; }
    const std::string& soundPath() const { return soundPath_; }
    AnimalState state() const { return state_; }

private:
    std::string name_;
    std::string soundPath_;
    AnimalState state_ = AnimalState::Idle;

    float groundY_;                 // altura de apoio (o y do scene.txt); o pulo parte dela
    float reactionTime_ = 0.0f;     // segundos desde o começo da reação
    float targetRotationY_ = 0.0f;  // giro que deixa o animal olhando para a câmera
};
