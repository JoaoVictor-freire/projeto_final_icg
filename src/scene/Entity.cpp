#include "scene/Entity.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <utility>

#include "Config.h"
#include "render/Model.h"
#include "render/Shader.h"

Entity::Entity(std::shared_ptr<const Model> model, const glm::vec3& position,
               float rotationYDegrees, float scale)
    : Entity(model->boundsMin(), model->boundsMax(), position, rotationYDegrees, scale) {
    model_ = std::move(model);
}

Entity::Entity(const glm::vec3& boundsMin, const glm::vec3& boundsMax, const glm::vec3& position,
               float rotationYDegrees, float scale)
    : position_(position), rotationY_(rotationYDegrees), scale_(scale) {
    // Pegada do objeto no chão: a caixa do modelo vista de cima, com a escala.
    glm::vec3 min = boundsMin * scale_;
    glm::vec3 max = boundsMax * scale_;
    if (max.y - min.y >= config::kStepOverHeight) {
        localCircles_ = circlesForRectangle(glm::vec2(min.x, min.z), glm::vec2(max.x, max.z),
                                            config::kMinCollisionRadius);
    }
}

glm::mat4 Entity::modelMatrix() const {
    // As transformações valem da última para a primeira: primeiro a escala,
    // depois o balanço em Z, o giro em torno do eixo Y e, por fim, a posição.
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), position_);
    matrix = glm::rotate(matrix, glm::radians(rotationY_), glm::vec3(0.0f, 1.0f, 0.0f));
    if (rollZ_ != 0.0f) {
        matrix = glm::rotate(matrix, glm::radians(rollZ_), glm::vec3(0.0f, 0.0f, 1.0f));
    }
    matrix = glm::scale(matrix, glm::vec3(scale_));
    return matrix;
}

void Entity::draw(const Shader& shader) const {
    if (!model_) {
        return;
    }
    setTransformUniforms(shader);
    model_->draw(shader);
}

void Entity::drawDepth(const Shader& shader) const {
    if (!model_) {
        return;
    }
    shader.setMat4("uModel", modelMatrix());
    model_->drawGeometry();
}

void Entity::setTransformUniforms(const Shader& shader) const {
    glm::mat4 model = modelMatrix();
    shader.setMat4("uModel", model);
    // Matriz normal: a inversa transposta da parte 3x3 da matriz do modelo.
    // Mantém as normais perpendiculares às faces mesmo com escala.
    shader.setMat3("uNormalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
}

std::vector<Circle> Entity::collisionCircles() const {
    std::vector<Circle> circles;
    circles.reserve(localCircles_.size());
    for (const Circle& local : localCircles_) {
        circles.push_back({toWorldXZ(local.center), local.radius});
    }
    return circles;
}

void Entity::setLocalCollisionBoxes(const std::vector<LocalBoxXZ>& boxes, float minRadius) {
    localCircles_.clear();
    for (const LocalBoxXZ& box : boxes) {
        std::vector<Circle> part =
            circlesForRectangle(box.min * scale_, box.max * scale_, minRadius);
        localCircles_.insert(localCircles_.end(), part.begin(), part.end());
    }
}

glm::vec2 Entity::toWorldXZ(const glm::vec2& local) const {
    // Mesmo giro da glm::rotate em torno do eixo Y; depois soma a posição.
    float angle = glm::radians(rotationY_);
    float c = std::cos(angle);
    float s = std::sin(angle);
    return glm::vec2(position_.x + c * local.x + s * local.y,
                     position_.z - s * local.x + c * local.y);
}
