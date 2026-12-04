#include "scene/Entity.h"

#include <glm/gtc/matrix_transform.hpp>

#include <utility>

#include "render/Model.h"
#include "render/Shader.h"

Entity::Entity(std::shared_ptr<const Model> model, const glm::vec3& position,
               float rotationYDegrees, float scale)
    : model_(std::move(model)), position_(position), rotationY_(rotationYDegrees), scale_(scale) {}

glm::mat4 Entity::modelMatrix() const {
    // As transformações valem da última para a primeira: primeiro a escala,
    // depois o giro em torno do eixo Y e, por fim, a mudança de posição.
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), position_);
    matrix = glm::rotate(matrix, glm::radians(rotationY_), glm::vec3(0.0f, 1.0f, 0.0f));
    matrix = glm::scale(matrix, glm::vec3(scale_));
    return matrix;
}

void Entity::draw(const Shader& shader) const {
    glm::mat4 model = modelMatrix();
    shader.setMat4("uModel", model);
    // Matriz normal: a inversa transposta da parte 3x3 da matriz do modelo.
    // Mantém as normais perpendiculares às faces mesmo com escala.
    shader.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
    model_->draw(shader);
}
