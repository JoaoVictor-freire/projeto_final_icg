#include "render/SkinnedModel.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/common.hpp>
#include <glm/exponential.hpp>
#include <glm/mat4x4.hpp>

#include <cstdio>
#include <limits>

#include "anim/Animator.h"
#include "render/AssimpMaterial.h"
#include "render/GL.h"
#include "render/Texture.h"

namespace {

glm::vec3 toGlm(const aiVector3D& v) {
    return glm::vec3(v.x, v.y, v.z);
}

}  // namespace

SkinnedModel::SkinnedModel(const std::string& path) {
    loaded_ = loadFromFile(path);
}

void SkinnedModel::draw(const std::vector<glm::mat4>& boneMatrices) const {
    for (const Part& part : parts_) {
        if (part.texture) {
            glEnable(GL_TEXTURE_2D);
            part.texture->bind();
        } else {
            glDisable(GL_TEXTURE_2D);
        }
        part.mesh.draw(boneMatrices);
    }
    glDisable(GL_TEXTURE_2D);
}

void SkinnedModel::drawGeometry(const std::vector<glm::mat4>& boneMatrices) const {
    for (const Part& part : parts_) {
        part.mesh.drawGeometry(boneMatrices);
    }
}

bool SkinnedModel::loadFromFile(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |
        aiProcess_GenNormals |
        aiProcess_JoinIdenticalVertices |
        aiProcess_LimitBoneWeights);  // no máximo 4 ossos por vértice (o tamanho de boneIds)
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        std::fprintf(stderr, "Aviso: não foi possível carregar o modelo animado %s (%s).\n",
                     path.c_str(), importer.GetErrorString());
        return false;
    }

    animation_ = loadAnimationData(scene);
    if (animation_.bones.empty()) {
        std::fprintf(stderr, "Aviso: %s não tem ossos; usando o modelo estático.\n", path.c_str());
        return false;
    }
    if (animation_.bones.size() > static_cast<size_t>(kMaxBones)) {
        std::fprintf(stderr, "Aviso: %s tem %zu ossos (máximo %d); usando o modelo estático.\n",
                     path.c_str(), animation_.bones.size(), kMaxBones);
        return false;
    }

    std::vector<glm::mat4> meshTransforms = meshBindTransforms(scene);

    std::string modelDir = directoryOf(path);
    TextureCache textureCache;
    boundsMin_ = glm::vec3(std::numeric_limits<float>::max());
    boundsMax_ = glm::vec3(std::numeric_limits<float>::lowest());

    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        const aiMesh* mesh = scene->mMeshes[m];
        const aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
        const glm::vec3 partColor = readMaterialColor(material);
        std::vector<VertexBones> vertexBones = readVertexBones(mesh, animation_.bones);

        std::vector<SkinnedVertex> vertices;
        vertices.reserve(mesh->mNumVertices);
        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            SkinnedVertex vertex;
            vertex.position = toGlm(mesh->mVertices[i]);
            vertex.normal = mesh->HasNormals() ? toGlm(mesh->mNormals[i]) : glm::vec3(0, 1, 0);
            vertex.texCoord = mesh->HasTextureCoords(0)
                                  ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y)
                                  : glm::vec2(0.0f);
            if (mesh->HasVertexColors(0)) {
                const aiColor4D& c = mesh->mColors[0][i];
                vertex.color = glm::vec3(c.r, c.g, c.b);
            }
            // Combina a cor do material na cor do vértice e ajusta para o espaço
            // de tela do pipeline fixo (GL_COLOR_MATERIAL + GL_MODULATE).
            vertex.color = glm::pow(glm::max(vertex.color * partColor, glm::vec3(0.0f)),
                                    glm::vec3(1.0f / 2.2f));
            vertex.boneIds = vertexBones[i].ids;
            vertex.boneWeights = vertexBones[i].weights;
            vertices.push_back(vertex);

            // Caixa na pose de repouso, como o PreTransformVertices do Model faria.
            glm::vec3 bindPosition = glm::vec3(meshTransforms[m] * glm::vec4(vertex.position, 1.0f));
            boundsMin_ = glm::min(boundsMin_, bindPosition);
            boundsMax_ = glm::max(boundsMax_, bindPosition);
        }

        std::vector<unsigned int> indices;
        indices.reserve(mesh->mNumFaces * 3);
        for (unsigned int f = 0; f < mesh->mNumFaces; f++) {
            const aiFace& face = mesh->mFaces[f];
            if (face.mNumIndices != 3) {
                continue;
            }
            indices.insert(indices.end(), {face.mIndices[0], face.mIndices[1], face.mIndices[2]});
        }

        parts_.push_back({SkinnedMesh(vertices, indices), partColor,
                          readMaterialTexture(scene, material, modelDir, textureCache)});
    }

    std::string clipNames;
    for (const AnimationClip& clip : animation_.clips) {
        clipNames += (clipNames.empty() ? "" : ", ") + clip.name();
    }
    glm::vec3 size = boundsMax_ - boundsMin_;
    std::printf("Modelo animado carregado: %s (%zu partes, %zu ossos, tamanho %.2f x %.2f x %.2f, "
                "animações: %s)\n",
                path.c_str(), parts_.size(), animation_.bones.size(), size.x, size.y, size.z,
                clipNames.c_str());
    return !parts_.empty();
}
