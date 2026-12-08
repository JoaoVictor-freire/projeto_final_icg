#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <memory>
#include <string>

#include "scene/Entity.h"

class Model;

// Porta articulada na dobradiça (origem local x = 0, z = 0 do modelo *_Door.obj).
// Gira suavemente em torno do eixo Y entre closedYaw e closedYaw + openDeltaYaw.
class Door : public Entity {
public:
    Door(std::shared_ptr<const Model> model, std::string soundPath, const glm::vec3& hingePosition,
         float closedYawDegrees, float scale, float openDeltaYawDegrees);

    // Alterna entre aberta e fechada. Retorna true para disparar o som opcional.
    bool toggle();

    // Avança a animação suave de abertura ou fechamento.
    void update(float deltaTime);

    bool isOpen() const { return isOpen_; }

    // true enquanto a folha da porta ainda cobre o vão (abertura menor que kDoorPassableAngle).
    bool blocksPassage() const;

    // Centro geométrico da folha da porta no plano XZ do mundo, acompanhando o giro atual.
    // Usado na detecção de mira (tecla E) tanto por fora quanto por dentro da construção.
    glm::vec2 interactionCenterXZ() const;

    const std::string& soundPath() const { return soundPath_; }

private:
    std::string soundPath_;
    float closedYaw_ = 0.0f;
    float openDeltaYaw_ = 95.0f;
    bool isOpen_ = false;
    glm::vec2 leafCenterLocal_{0.0f};  // centro da folha já multiplicado pela escala
};
