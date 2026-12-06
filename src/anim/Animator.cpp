#include "anim/Animator.h"

#include <algorithm>
#include <cmath>

Animator::Animator(const AnimationData* data)
    : data_(data),
      finalBoneMatrices_(kMaxBones, glm::mat4(1.0f)),
      previousBoneMatrices_(kMaxBones, glm::mat4(1.0f)) {}

void Animator::playClip(const AnimationClip* clip, bool loop, float blendDuration) {
    if (clip_ != nullptr && blendDuration > 0.0f) {
        std::copy(finalBoneMatrices_.begin(), finalBoneMatrices_.end(),
                  previousBoneMatrices_.begin());
        blendTime_ = 0.0f;
        blendDuration_ = blendDuration;
    } else {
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
    computeBoneTransforms(data_->root, glm::mat4(1.0f));

    if (blendDuration_ > 0.0f) {
        blendTime_ += deltaTime;
        float alpha = std::min(1.0f, blendTime_ / blendDuration_);
        int boneCount = std::min<int>(kMaxBones, static_cast<int>(data_->boneOffsets.size()));
        for (int i = 0; i < boneCount; ++i) {
            finalBoneMatrices_[i] =
                previousBoneMatrices_[i] * (1.0f - alpha) + finalBoneMatrices_[i] * alpha;
        }
        if (alpha >= 1.0f) {
            blendDuration_ = 0.0f;
        }
    }
}

void Animator::computeBoneTransforms(const NodeData& node, const glm::mat4& parentTransform) {
    // Sem clipe, ou se o clipe não mexe neste nó, vale a pose de repouso do arquivo.
    glm::mat4 localTransform = node.transformation;
    if (clip_) {
        if (const Bone* bone = clip_->boneForNode(node.index)) {
            localTransform = bone->update(currentTime_);
        }
    }
    glm::mat4 globalTransform = parentTransform * localTransform;

    if (node.boneId >= 0 && node.boneId < kMaxBones) {
        // offset: vértice da malha -> espaço do osso em repouso;
        // globalTransform: espaço do osso -> modelo, na pose atual.
        finalBoneMatrices_[node.boneId] =
            data_->globalInverseTransform * globalTransform * data_->boneOffsets[node.boneId];
    }

    for (const NodeData& child : node.children) {
        computeBoneTransforms(child, globalTransform);
    }
}
