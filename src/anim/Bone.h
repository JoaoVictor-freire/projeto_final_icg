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

// Quadros-chave de um nó da hierarquia dentro de uma animação. Não guarda
// estado: o mesmo clipe é compartilhado por todos os animais da mesma espécie.
class Bone {
public:
    explicit Bone(const aiNodeAnim* channel);
    Bone(std::string name, std::vector<KeyPosition> positions, std::vector<KeyRotation> rotations,
         std::vector<KeyScale> scales);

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
