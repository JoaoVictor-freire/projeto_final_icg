#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <memory>
#include <vector>

#include "scene/BuildingCollision.h"
#include "scene/Collision.h"

class Model;

// Objeto colocado na cena: um modelo com posição, giro em torno do eixo Y
// e escala. Vários objetos podem usar o mesmo modelo (ex.: várias cercas).
class Entity {
public:
    Entity(std::shared_ptr<const Model> model, const glm::vec3& position, float rotationYDegrees,
           float scale);
    virtual ~Entity() = default;

    // Matriz que leva o modelo das coordenadas do arquivo para o mundo.
    glm::mat4 modelMatrix() const;

    // Desenha o modelo usando glPushMatrix/glMultMatrixf na matriz GL_MODELVIEW atual.
    // Animal troca por um modelo animado quando ele existe.
    virtual void draw() const;

    // Só a geometria na posição do mundo: usado na projeção de sombras planas.
    virtual void drawGeometry() const;

    // Círculos de colisão no chão, já na posição e no giro atuais.
    // Fica vazio para objetos baixos, por cima dos quais dá para passar.
    std::vector<Circle> collisionCircles() const;

    // Substitui a colisão da caixa inteira por segmentos locais (ex.: paredes ocas).
    void setLocalCollisionBoxes(const std::vector<LocalBoxXZ>& boxes, float minRadius);

    const glm::vec3& position() const { return position_; }
    const std::shared_ptr<const Model>& model() const { return model_; }

protected:
    // Para subclasses que desenham outro tipo de modelo (animais animados):
    // recebe só a caixa do modelo, usada para os círculos de colisão.
    Entity(const glm::vec3& boundsMin, const glm::vec3& boundsMax, const glm::vec3& position,
           float rotationYDegrees, float scale);

    // Leva um ponto do chão do modelo (já com a escala) para o mundo.
    glm::vec2 toWorldXZ(const glm::vec2& local) const;

    std::shared_ptr<const Model> model_;  // nullptr quando a subclasse desenha outro modelo
    glm::vec3 position_;
    float rotationY_;     // graus
    float rollZ_ = 0.0f;  // inclinação lateral em graus (usada pelo andar procedural)
    float scale_;

    // Círculos de colisão em volta da origem do modelo, sem giro nem posição.
    std::vector<Circle> localCircles_;
};
