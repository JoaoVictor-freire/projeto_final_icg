#include "render/Model.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/common.hpp>

#include <cstdio>
#include <limits>

#include "Config.h"
#include "render/AssimpMaterial.h"
#include "render/Shader.h"
#include "render/Texture.h"

namespace {

glm::vec3 toGlm(const aiVector3D& v) {
    return glm::vec3(v.x, v.y, v.z);
}

}  // namespace

Model::Model(const std::string& path) {
    loaded_ = loadFromFile(path);
    if (!loaded_) {
        createFallbackCube();
    }
}

void Model::draw(const Shader& shader) const {
    for (const Part& part : parts_) {
        shader.setVec3("uMaterialColor", part.color);
        if (part.texture) {
            part.texture->bind(0);
            shader.setInt("uUseTexture", 1);
        } else {
            shader.setInt("uUseTexture", 0);
        }
        part.mesh.draw();
    }
}

void Model::drawInstanced(const Shader& shader, unsigned int instanceVbo, int instanceCount) const {
    for (const Part& part : parts_) {
        shader.setVec3("uMaterialColor", part.color);
        if (part.texture) {
            part.texture->bind(0);
            shader.setInt("uUseTexture", 1);
        } else {
            shader.setInt("uUseTexture", 0);
        }
        part.mesh.drawInstanced(instanceVbo, instanceCount);
    }
}

void Model::drawGeometry() const {
    for (const Part& part : parts_) {
        part.mesh.draw();
    }
}

void Model::drawGeometryInstanced(unsigned int instanceVbo, int instanceCount) const {
    for (const Part& part : parts_) {
        part.mesh.drawInstanced(instanceVbo, instanceCount);
    }
}

bool Model::loadFromFile(const std::string& path) {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(
        path,
        aiProcess_Triangulate |              // polígonos viram triângulos
        aiProcess_GenNormals |               // cria normais se o arquivo não tiver (etapa 5)
        aiProcess_JoinIdenticalVertices |    // reaproveita vértices repetidos
        aiProcess_PreTransformVertices);     // aplica nos vértices as transformações da hierarquia
                                             // de nós (posição, rotação e escala de cada parte)
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        std::fprintf(stderr, "Aviso: não foi possível carregar o modelo %s (%s); usando um cubo.\n",
                     path.c_str(), importer.GetErrorString());
        return false;
    }

    std::string modelDir = directoryOf(path);
    TextureCache textureCache;
    boundsMin_ = glm::vec3(std::numeric_limits<float>::max());
    boundsMax_ = glm::vec3(std::numeric_limits<float>::lowest());

    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        const aiMesh* mesh = scene->mMeshes[m];

        std::vector<Vertex> vertices;
        vertices.reserve(mesh->mNumVertices);
        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            Vertex vertex;
            vertex.position = toGlm(mesh->mVertices[i]);
            vertex.normal = mesh->HasNormals() ? toGlm(mesh->mNormals[i]) : glm::vec3(0, 1, 0);
            vertex.texCoord = mesh->HasTextureCoords(0)
                                  ? glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y)
                                  : glm::vec2(0.0f);
            if (mesh->HasVertexColors(0)) {
                const aiColor4D& c = mesh->mColors[0][i];
                vertex.color = glm::vec3(c.r, c.g, c.b);
            }
            vertices.push_back(vertex);

            boundsMin_ = glm::min(boundsMin_, vertex.position);
            boundsMax_ = glm::max(boundsMax_, vertex.position);
        }

        std::vector<unsigned int> indices;
        indices.reserve(mesh->mNumFaces * 3);
        for (unsigned int f = 0; f < mesh->mNumFaces; f++) {
            const aiFace& face = mesh->mFaces[f];
            // Depois do Triangulate só sobram triângulos, pontos e linhas;
            // pontos e linhas são ignorados.
            if (face.mNumIndices != 3) {
                continue;
            }
            indices.insert(indices.end(), {face.mIndices[0], face.mIndices[1], face.mIndices[2]});
        }

        const aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
        parts_.push_back({Mesh(vertices, indices), readMaterialColor(material),
                          readMaterialTexture(scene, material, modelDir, textureCache)});
    }

    glm::vec3 size = boundsMax_ - boundsMin_;
    std::printf("Modelo carregado: %s (%zu partes, tamanho %.2f x %.2f x %.2f)\n", path.c_str(),
                parts_.size(), size.x, size.y, size.z);
    return !parts_.empty();
}

void Model::createFallbackCube() {
    parts_.clear();
    parts_.push_back({Mesh::createCube(), config::kMissingModelColor, nullptr});
    boundsMin_ = glm::vec3(-0.5f, 0.0f, -0.5f);
    boundsMax_ = glm::vec3(0.5f, 1.0f, 0.5f);
}
