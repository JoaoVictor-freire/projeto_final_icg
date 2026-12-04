#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <memory>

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

    const glm::vec3& position() const { return position_; }

protected:
    std::shared_ptr<const Model> model_;
    glm::vec3 position_;
    float rotationY_;  // graus
    float scale_;
};
