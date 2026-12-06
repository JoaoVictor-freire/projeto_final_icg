#pragma once

#include <glm/gtc/quaternion.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <string>
#include <vector>

struct aiNodeAnim;

// Osso usado pela malha: posição no vetor de matrizes do shader e matriz
// "offset", que leva o vértice do espaço da malha para o espaço do osso
// (na pose de repouso).
struct BoneInfo {
    int id;
    glm::mat4 offset;
};

// Quadros-chave de um osso. timeStamp está em "ticks" da animação.
struct KeyPosition {
    glm::vec3 value;
    float timeStamp;
};

struct KeyRotation {
    glm::quat value;
    float timeStamp;
};

struct KeyScale {
    glm::vec3 value;
    float timeStamp;
};

// Pose local decomposta em translação, rotação (quatérnion) e escala.
struct LocalPose {
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};
};

// Compõe uma matriz 4x4 na mesma ordem do Assimp: T * R * S.
glm::mat4 composeTransform(const LocalPose& pose);

// Mistura duas poses locais com interpolação linear em posição/escala e
// SLERP pelo arco mais curto na rotação.
LocalPose blendPose(const LocalPose& a, const LocalPose& b, float alpha);

// Quadros-chave de um nó da hierarquia dentro de uma animação. Não guarda
// estado: o mesmo clipe é compartilhado por todos os animais da mesma espécie.
class Bone {
public:
    explicit Bone(const aiNodeAnim* channel);
    Bone(std::string name, std::vector<KeyPosition> positions, std::vector<KeyRotation> rotations,
         std::vector<KeyScale> scales);

    // Pose local (posição, rotação, escala) no instante animationTime (em ticks).
    LocalPose sample(float animationTime) const;

    // Transformação local do nó no instante animationTime (em ticks):
    // posição e escala interpoladas linearmente; rotação com slerp.
    glm::mat4 update(float animationTime) const;

    const std::string& name() const { return name_; }

private:
    std::string name_;
    std::vector<KeyPosition> positions_;
    std::vector<KeyRotation> rotations_;
    std::vector<KeyScale> scales_;
};
