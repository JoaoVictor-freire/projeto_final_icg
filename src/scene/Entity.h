#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <memory>
#include <vector>

#include "scene/Collision.h"

class Model;
class Shader;

// Objeto colocado na cena: um modelo com posição, giro em torno do eixo Y
// e escala. Vários objetos podem usar o mesmo modelo (ex.: várias cercas).
class Entity {
public:
    Entity(std::shared_ptr<const Model> model, const glm::vec3& position, float rotationYDegrees,
           float scale);
    virtual ~Entity() = default;

    // Matriz que leva o modelo das coordenadas do arquivo para o mundo.
    glm::mat4 modelMatrix() const;

    void draw(const Shader& shader) const;

    // Círculos de colisão no chão, já na posição e no giro atuais.
    // Fica vazio para objetos baixos, por cima dos quais dá para passar.
    std::vector<Circle> collisionCircles() const;

    const glm::vec3& position() const { return position_; }

protected:
    // Leva um ponto do chão do modelo (já com a escala) para o mundo.
    glm::vec2 toWorldXZ(const glm::vec2& local) const;

    std::shared_ptr<const Model> model_;
    glm::vec3 position_;
    float rotationY_;  // graus
    float scale_;

    // Círculos de colisão em volta da origem do modelo, sem giro nem posição.
    std::vector<Circle> localCircles_;
};
