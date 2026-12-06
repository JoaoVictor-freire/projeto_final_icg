#include "anim/Animator.h"

#include <algorithm>
#include <cmath>

Animator::Animator(const AnimationData* data)
    : data_(data), finalBoneMatrices_(kMaxBones, glm::mat4(1.0f)) {}

void Animator::playClip(const AnimationClip* clip, bool loop, float blendDuration) {
    if (clip_ != nullptr && blendDuration > 0.0f) {
        previousClip_ = clip_;
        previousTime_ = currentTime_;
        blendTime_ = 0.0f;
        blendDuration_ = blendDuration;
    } else {
        previousClip_ = nullptr;
        previousTime_ = 0.0f;
        blendTime_ = 0.0f;
        blendDuration_ = 0.0f;
    }
    clip_ = clip;
    loop_ = loop;
    currentTime_ = 0.0f;
    finished_ = false;
}

void Animator::update(float deltaTime) {
    if (!data_) {
        return;
    }
    if (clip_ && clip_->duration() > 0.0f) {
        currentTime_ += clip_->ticksPerSecond() * deltaTime;
        if (loop_) {
            currentTime_ = std::fmod(currentTime_, clip_->duration());
        } else if (currentTime_ >= clip_->duration()) {
            currentTime_ = clip_->duration();  // para no último quadro
            finished_ = true;
        }
    }

    float blendAlpha = 1.0f;
    if (previousClip_ && blendDuration_ > 0.0f) {
        blendTime_ += deltaTime;
        blendAlpha = std::min(1.0f, blendTime_ / blendDuration_);
        if (blendAlpha >= 1.0f) {
            previousClip_ = nullptr;
            blendDuration_ = 0.0f;
        }
    }

    computeBoneTransforms(data_->root, glm::mat4(1.0f), blendAlpha);
}

void Animator::computeBoneTransforms(const NodeData& node, const glm::mat4& parentTransform,
                                     float blendAlpha) {
    // Sem clipe, ou se o clipe não mexe neste nó, vale a pose de repouso do arquivo.
    glm::mat4 localTransform = node.transformation;
    const Bone* curBone = clip_ ? clip_->boneForNode(node.index) : nullptr;
    const Bone* prevBone = previousClip_ ? previousClip_->boneForNode(node.index) : nullptr;

    if (prevBone && curBone) {
        LocalPose a = prevBone->sample(previousTime_);
        LocalPose b = curBone->sample(currentTime_);
        localTransform = composeTransform(blendPose(a, b, blendAlpha));
    } else if (curBone) {
        localTransform = curBone->update(currentTime_);
    } else if (prevBone) {
        localTransform = prevBone->update(previousTime_);
    }
    glm::mat4 globalTransform = parentTransform * localTransform;

    if (node.boneId >= 0 && node.boneId < kMaxBones) {
        // offset: vértice da malha -> espaço do osso em repouso;
        // globalTransform: espaço do osso -> modelo, na pose atual.
        finalBoneMatrices_[node.boneId] =
            data_->globalInverseTransform * globalTransform * data_->boneOffsets[node.boneId];
    }

    for (const NodeData& child : node.children) {
        computeBoneTransforms(child, globalTransform, blendAlpha);
    }
}
