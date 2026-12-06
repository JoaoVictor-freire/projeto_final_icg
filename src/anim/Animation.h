#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

#include <map>
#include <string>
#include <vector>

#include "anim/Bone.h"

struct aiAnimation;
struct aiMesh;
struct aiScene;

// Nó da hierarquia do arquivo (ossos e também nós que não são ossos, como
// "Armature"), com a transformação em relação ao nó pai.
struct NodeData {
    std::string name;
    glm::mat4 transformation;
    std::vector<NodeData> children;
    int boneId = -1;  // posição em uBoneMatrices, ou -1 se o nó não deforma a malha
    int index = 0;    // posição do nó na árvore (pré-ordem), usada pelos clipes
};

// Uma animação do arquivo (ex.: "Armature|Walk"), com os quadros-chave de cada nó.
class AnimationClip {
public:
    // nodeIndexByName liga cada canal da animação ao NodeData::index do nó;
    // nodeCount é o total de nós da hierarquia.
    AnimationClip(const aiAnimation* animation, const std::map<std::string, int>& nodeIndexByName,
                  int nodeCount);

    const std::string& name() const { return name_; }
    float duration() const { return duration_; }  // em ticks
    float ticksPerSecond() const { return ticksPerSecond_; }

    // Quadros-chave do nó, ou nullptr se a animação não mexe nele. O(1):
    // o canal de cada nó é resolvido uma vez, ao carregar.
    const Bone* boneForNode(int nodeIndex) const {
        int bone = boneIndexByNode_[nodeIndex];
        return bone >= 0 ? &bones_[bone] : nullptr;
    }

private:
    std::string name_;
    float duration_;
    float ticksPerSecond_;
    std::vector<Bone> bones_;
    std::vector<int> boneIndexByNode_;  // NodeData::index -> posição em bones_, ou -1
};

// Esqueleto e animações de um arquivo.
struct AnimationData {
    std::map<std::string, BoneInfo> bones;  // ossos pelo nome (usado ao ler os pesos)
    std::vector<glm::mat4> boneOffsets;     // matriz offset de cada osso, pelo BoneInfo::id
    NodeData root;
    // Inversa da transformação da raiz: leva o resultado de volta ao espaço
    // do modelo (é a identidade nos FBX dos animais).
    glm::mat4 globalInverseTransform{1.0f};
    std::vector<AnimationClip> clips;

    // Clipe cujo nome é keyword, ignorando o prefixo "Armature|" do Blender:
    // "Walk" acha "Armature|Walk" ou "Walk", mas não "WalkSlow". nullptr se não houver.
    const AnimationClip* findClip(const std::string& keyword) const;
};

// Lê ossos (de todas as malhas), hierarquia e animações de uma cena carregada
// sem aiProcess_PreTransformVertices.
AnimationData loadAnimationData(const aiScene* scene);

// Ossos que influenciam um vértice: até 4 (o aiProcess_LimitBoneWeights
// garante), com pesos que somam 1. Ids sem uso ficam em -1.
struct VertexBones {
    glm::ivec4 ids{-1};
    glm::vec4 weights{0.0f};
};

// Ossos e pesos de cada vértice da malha, com os ids de bones.
std::vector<VertexBones> readVertexBones(const aiMesh* mesh,
                                         const std::map<std::string, BoneInfo>& bones);

// Transformação de cada malha (pelo índice em aiScene::mMeshes) na pose de
// repouso: o que o aiProcess_PreTransformVertices aplicaria nos vértices.
std::vector<glm::mat4> meshBindTransforms(const aiScene* scene);
