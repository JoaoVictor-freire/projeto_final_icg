#include "anim/Bone.h"

#include <assimp/anim.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <utility>

namespace {

// Interpola uma lista de quadros-chave no instante time. Antes do primeiro
// quadro vale o primeiro; depois do último, o último. mix(a, b, t) faz a
// mistura entre dois valores (linear ou slerp).
template <typename Key, typename Value, typename Mix>
Value sampleKeys(const std::vector<Key>& keys, float time, const Value& fallback, Mix mix) {
    if (keys.empty()) {
        return fallback;
    }
    // Primeiro quadro com timeStamp > time (busca binária: os quadros estão em ordem).
    auto next = std::upper_bound(keys.begin(), keys.end(), time,
                                 [](float t, const Key& key) { return t < key.timeStamp; });
    if (next == keys.begin()) {
        return keys.front().value;
    }
    if (next == keys.end()) {
        return keys.back().value;
    }
    const Key& previous = *(next - 1);
    float factor = (time - previous.timeStamp) / (next->timeStamp - previous.timeStamp);
    return mix(previous.value, next->value, factor);
}

glm::vec3 lerp(const glm::vec3& a, const glm::vec3& b, float t) {
    return glm::mix(a, b, t);
}

glm::quat slerp(const glm::quat& a, const glm::quat& b, float t) {
    return glm::normalize(glm::slerp(a, b, t));
}

}  // namespace

glm::mat4 composeTransform(const LocalPose& pose) {
    // Mesma ordem do Assimp: escala, depois rotação, depois translação.
    glm::mat4 transform = glm::translate(glm::mat4(1.0f), pose.position);
    transform *= glm::mat4_cast(pose.rotation);
    return glm::scale(transform, pose.scale);
}

LocalPose blendPose(const LocalPose& a, const LocalPose& b, float alpha) {
    return {
        glm::mix(a.position, b.position, alpha),
        glm::normalize(glm::slerp(a.rotation, b.rotation, alpha)),
        glm::mix(a.scale, b.scale, alpha),
    };
}

Bone::Bone(const aiNodeAnim* channel) : name_(channel->mNodeName.C_Str()) {
    positions_.reserve(channel->mNumPositionKeys);
    for (unsigned int i = 0; i < channel->mNumPositionKeys; i++) {
        const aiVectorKey& key = channel->mPositionKeys[i];
        positions_.push_back({glm::vec3(key.mValue.x, key.mValue.y, key.mValue.z),
                              static_cast<float>(key.mTime)});
    }
    rotations_.reserve(channel->mNumRotationKeys);
    for (unsigned int i = 0; i < channel->mNumRotationKeys; i++) {
        const aiQuatKey& key = channel->mRotationKeys[i];
        // glm::quat recebe (w, x, y, z).
        rotations_.push_back({glm::quat(key.mValue.w, key.mValue.x, key.mValue.y, key.mValue.z),
                              static_cast<float>(key.mTime)});
    }
    scales_.reserve(channel->mNumScalingKeys);
    for (unsigned int i = 0; i < channel->mNumScalingKeys; i++) {
        const aiVectorKey& key = channel->mScalingKeys[i];
        scales_.push_back({glm::vec3(key.mValue.x, key.mValue.y, key.mValue.z),
                           static_cast<float>(key.mTime)});
    }
}

Bone::Bone(std::string name, std::vector<KeyPosition> positions,
           std::vector<KeyRotation> rotations, std::vector<KeyScale> scales)
    : name_(std::move(name)),
      positions_(std::move(positions)),
      rotations_(std::move(rotations)),
      scales_(std::move(scales)) {}

LocalPose Bone::sample(float animationTime) const {
    return {
        sampleKeys(positions_, animationTime, glm::vec3(0.0f), lerp),
        sampleKeys(rotations_, animationTime, glm::quat(1.0f, 0.0f, 0.0f, 0.0f), slerp),
        sampleKeys(scales_, animationTime, glm::vec3(1.0f), lerp),
    };
}

glm::mat4 Bone::update(float animationTime) const {
    return composeTransform(sample(animationTime));
}
