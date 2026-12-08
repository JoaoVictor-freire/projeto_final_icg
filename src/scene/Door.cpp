#include "scene/Door.h"

#include <cmath>
#include <utility>

#include "Config.h"
#include "render/Model.h"
#include "scene/Interaction.h"

Door::Door(std::shared_ptr<const Model> model, std::string soundPath,
           const glm::vec3& hingePosition, float closedYawDegrees, float scale,
           float openDeltaYawDegrees)
    : Entity(std::move(model), hingePosition, closedYawDegrees, scale),
      soundPath_(std::move(soundPath)),
      closedYaw_(closedYawDegrees),
      openDeltaYaw_(openDeltaYawDegrees) {
    if (model_) {
        glm::vec3 min = model_->boundsMin() * scale_;
        glm::vec3 max = model_->boundsMax() * scale_;
        leafCenterLocal_ = glm::vec2((min.x + max.x) * 0.5f, (min.z + max.z) * 0.5f);

        // Usa círculos mais finos na folha da porta para não invadir além dos batentes.
        if (max.y - min.y >= config::kStepOverHeight) {
            localCircles_ = circlesForRectangle(glm::vec2(min.x, min.z), glm::vec2(max.x, max.z),
                                                config::kWallCollisionRadius);
        }
    }
}

bool Door::toggle() {
    isOpen_ = !isOpen_;
    return true;
}

void Door::update(float deltaTime) {
    float targetYaw = closedYaw_ + (isOpen_ ? openDeltaYaw_ : 0.0f);
    rotationY_ = turnTowards(rotationY_, targetYaw, config::kDoorOpenSpeed * deltaTime);
}

bool Door::blocksPassage() const {
    float openedDegrees = std::fmod(rotationY_ - closedYaw_ + 540.0f, 360.0f) - 180.0f;
    return std::fabs(openedDegrees) < config::kDoorPassableAngle;
}

glm::vec2 Door::interactionCenterXZ() const {
    return toWorldXZ(leafCenterLocal_);
}
