#include "render/Model.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/common.hpp>
#include <glm/exponential.hpp>

#include <cstdio>
#include <limits>

#include "Config.h"
#include "render/AssimpMaterial.h"
#include "render/GL.h"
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

void Model::draw() const {
    for (const Part& part : parts_) {
        if (part.texture) {
            glEnable(GL_TEXTURE_2D);
            part.texture->bind();
        } else {
            glDisable(GL_TEXTURE_2D);
        }
        part.mesh.draw();
    }
    glDisable(GL_TEXTURE_2D);
}

void Model::drawGeometry() const {
    for (const Part& part : parts_) {
        part.mesh.drawGeometry();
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
        const aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
        const glm::vec3 partColor = readMaterialColor(material);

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
            // Combina a cor do material na cor do vértice e ajusta para o espaço
            // de tela do pipeline fixo (GL_COLOR_MATERIAL + GL_MODULATE).
            vertex.color = glm::pow(glm::max(vertex.color * partColor, glm::vec3(0.0f)),
                                    glm::vec3(1.0f / 2.2f));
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

        parts_.push_back({Mesh(vertices, indices), partColor,
                          readMaterialTexture(scene, material, modelDir, textureCache)});
    }

    glm::vec3 size = boundsMax_ - boundsMin_;
    std::printf("Modelo carregado: %s (%zu partes, tamanho %.2f x %.2f x %.2f)\n", path.c_str(),
                parts_.size(), size.x, size.y, size.z);
    return !parts_.empty();
}

void Model::createFallbackCube() {
    parts_.clear();

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    // Acrescenta uma face quadrada já tingida com a cor de modelo ausente,
    // pois Mesh::draw() usa GL_COLOR_ARRAY.
    auto addFace = [&](const glm::vec3& normal, const glm::vec3 (&corners)[4]) {
        unsigned int first = static_cast<unsigned int>(vertices.size());
        const glm::vec2 uvs[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
        for (int i = 0; i < 4; i++) {
            vertices.push_back({corners[i], normal, uvs[i], config::kMissingModelColor});
        }
        indices.insert(indices.end(), {first, first + 1, first + 2, first + 2, first + 3, first});
    };

    const float h = 0.5f;  // metade do lado
    addFace({0, 1, 0}, {{-h, 1, h}, {h, 1, h}, {h, 1, -h}, {-h, 1, -h}});      // cima
    addFace({0, -1, 0}, {{-h, 0, -h}, {h, 0, -h}, {h, 0, h}, {-h, 0, h}});     // baixo
    addFace({0, 0, 1}, {{-h, 0, h}, {h, 0, h}, {h, 1, h}, {-h, 1, h}});        // frente (+Z)
    addFace({0, 0, -1}, {{h, 0, -h}, {-h, 0, -h}, {-h, 1, -h}, {h, 1, -h}});   // trás (-Z)
    addFace({1, 0, 0}, {{h, 0, h}, {h, 0, -h}, {h, 1, -h}, {h, 1, h}});        // direita (+X)
    addFace({-1, 0, 0}, {{-h, 0, -h}, {-h, 0, h}, {-h, 1, h}, {-h, 1, -h}});   // esquerda (-X)

    parts_.push_back({Mesh(vertices, indices), config::kMissingModelColor, nullptr});
    boundsMin_ = glm::vec3(-0.5f, 0.0f, -0.5f);
    boundsMax_ = glm::vec3(0.5f, 1.0f, 0.5f);
}
