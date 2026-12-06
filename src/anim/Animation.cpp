#include "anim/Animation.h"

#include <assimp/scene.h>

namespace {

// aiMatrix4x4 guarda por linhas; glm::mat4, por colunas. Por isso a transposta.
glm::mat4 toGlm(const aiMatrix4x4& m) {
    return glm::transpose(glm::mat4(m.a1, m.a2, m.a3, m.a4, m.b1, m.b2, m.b3, m.b4,
                                    m.c1, m.c2, m.c3, m.c4, m.d1, m.d2, m.d3, m.d4));
}

// Copia a hierarquia de nós, numerando-os em pré-ordem e ligando cada um ao seu osso.
void readHierarchy(const aiNode* source, NodeData& node, const std::map<std::string, BoneInfo>& bones,
                   std::map<std::string, int>& nodeIndexByName, int& nodeCount) {
    node.name = source->mName.C_Str();
    node.transformation = toGlm(source->mTransformation);
    node.index = nodeCount++;
    nodeIndexByName[node.name] = node.index;

    auto bone = bones.find(node.name);
    node.boneId = bone != bones.end() ? bone->second.id : -1;

    node.children.resize(source->mNumChildren);
    for (unsigned int i = 0; i < source->mNumChildren; i++) {
        readHierarchy(source->mChildren[i], node.children[i], bones, nodeIndexByName, nodeCount);
    }
}

// Acumula as transformações da raiz até cada nó e guarda a das malhas.
void collectMeshTransforms(const aiNode* node, const glm::mat4& parentTransform,
                           std::vector<glm::mat4>& meshTransforms) {
    glm::mat4 transform = parentTransform * toGlm(node->mTransformation);
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
        meshTransforms[node->mMeshes[i]] = transform;
    }
    for (unsigned int i = 0; i < node->mNumChildren; i++) {
        collectMeshTransforms(node->mChildren[i], transform, meshTransforms);
    }
}

}  // namespace

AnimationClip::AnimationClip(const aiAnimation* animation,
                             const std::map<std::string, int>& nodeIndexByName, int nodeCount)
    : name_(animation->mName.C_Str()),
      duration_(static_cast<float>(animation->mDuration)),
      // Alguns arquivos não informam a velocidade; 25 ticks/s é o padrão do Assimp.
      ticksPerSecond_(animation->mTicksPerSecond > 0.0 ? static_cast<float>(animation->mTicksPerSecond)
                                                       : 25.0f),
      boneIndexByNode_(nodeCount, -1) {
    bones_.reserve(animation->mNumChannels);
    for (unsigned int i = 0; i < animation->mNumChannels; i++) {
        const aiNodeAnim* channel = animation->mChannels[i];
        auto node = nodeIndexByName.find(channel->mNodeName.C_Str());
        if (node == nodeIndexByName.end()) {
            continue;  // canal de um nó que não existe na hierarquia
        }
        boneIndexByNode_[node->second] = static_cast<int>(bones_.size());
        bones_.emplace_back(channel);
    }
}

const AnimationClip* AnimationData::findClip(const std::string& keyword) const {
    for (const AnimationClip& clip : clips) {
        const std::string& name = clip.name();
        size_t bar = name.find_last_of('|');
        std::string shortName = bar == std::string::npos ? name : name.substr(bar + 1);
        if (shortName == keyword || name == keyword) {
            return &clip;
        }
    }
    return nullptr;
}

AnimationData loadAnimationData(const aiScene* scene) {
    AnimationData data;

    // Ossos de todas as malhas; um osso usado por várias malhas recebe um id só.
    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        const aiMesh* mesh = scene->mMeshes[m];
        for (unsigned int b = 0; b < mesh->mNumBones; b++) {
            const aiBone* bone = mesh->mBones[b];
            std::string name = bone->mName.C_Str();
            if (data.bones.count(name) == 0) {
                int id = static_cast<int>(data.boneOffsets.size());
                glm::mat4 offset = toGlm(bone->mOffsetMatrix);
                data.bones[name] = {id, offset};
                data.boneOffsets.push_back(offset);
            }
        }
    }

    std::map<std::string, int> nodeIndexByName;
    int nodeCount = 0;
    readHierarchy(scene->mRootNode, data.root, data.bones, nodeIndexByName, nodeCount);
    data.globalInverseTransform = glm::inverse(data.root.transformation);

    data.clips.reserve(scene->mNumAnimations);
    for (unsigned int i = 0; i < scene->mNumAnimations; i++) {
        data.clips.emplace_back(scene->mAnimations[i], nodeIndexByName, nodeCount);
    }
    return data;
}

std::vector<VertexBones> readVertexBones(const aiMesh* mesh,
                                         const std::map<std::string, BoneInfo>& bones) {
    std::vector<VertexBones> result(mesh->mNumVertices);
    for (unsigned int b = 0; b < mesh->mNumBones; b++) {
        const aiBone* bone = mesh->mBones[b];
        int id = bones.at(bone->mName.C_Str()).id;
        for (unsigned int w = 0; w < bone->mNumWeights; w++) {
            const aiVertexWeight& weight = bone->mWeights[w];
            VertexBones& vertex = result[weight.mVertexId];
            // Ocupa a primeira das 4 posições livres.
            for (int slot = 0; slot < 4; slot++) {
                if (vertex.ids[slot] < 0) {
                    vertex.ids[slot] = id;
                    vertex.weights[slot] = weight.mWeight;
                    break;
                }
            }
        }
    }

    // O LimitBoneWeights descarta os pesos menores e a soma pode não dar 1.
    // Normalizar evita que o vértice "encolha" em direção à origem.
    for (VertexBones& vertex : result) {
        float total = vertex.weights.x + vertex.weights.y + vertex.weights.z + vertex.weights.w;
        if (total > 0.0f) {
            vertex.weights /= total;
        }
    }
    return result;
}

std::vector<glm::mat4> meshBindTransforms(const aiScene* scene) {
    std::vector<glm::mat4> meshTransforms(scene->mNumMeshes, glm::mat4(1.0f));
    collectMeshTransforms(scene->mRootNode, glm::mat4(1.0f), meshTransforms);
    return meshTransforms;
}
