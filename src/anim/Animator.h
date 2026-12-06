#pragma once

#include <glm/mat4x4.hpp>

#include <vector>

#include "anim/Animation.h"

// Tamanho do vetor uBoneMatrices em shaders/skinned.vert.
constexpr int kMaxBones = 100;

// Toca um clipe de um esqueleto e calcula, a cada quadro, a matriz final de
// cada osso. Cada animal tem o seu Animator, então vários animais da mesma
// espécie (que compartilham o AnimationData) se movem de forma independente.
class Animator {
public:
    // data pode ser nullptr: todas as matrizes ficam identidade.
    explicit Animator(const AnimationData* data = nullptr);

    // Começa o clipe do início. clip == nullptr mostra a pose de repouso.
    void playClip(const AnimationClip* clip, bool loop = true);

    // Avança o tempo e recalcula finalBoneMatrices(). Não aloca memória.
    void update(float deltaTime);

    const std::vector<glm::mat4>& finalBoneMatrices() const { return finalBoneMatrices_; }
    const AnimationClip* currentClip() const { return clip_; }

    // true quando um clipe sem repetição chegou ao último quadro.
    bool finished() const { return finished_; }

private:
    // Desce a hierarquia acumulando as transformações dos pais.
    void computeBoneTransforms(const NodeData& node, const glm::mat4& parentTransform);

    const AnimationData* data_;
    const AnimationClip* clip_ = nullptr;
    float currentTime_ = 0.0f;  // em ticks
    bool loop_ = true;
    bool finished_ = false;
    std::vector<glm::mat4> finalBoneMatrices_;  // sempre kMaxBones matrizes
};
