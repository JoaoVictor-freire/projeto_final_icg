#include "render/Model.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/common.hpp>

#include <cstdio>
#include <limits>
#include <map>

#include "Config.h"
#include "render/Shader.h"
#include "render/Texture.h"

namespace {

// Texturas já lidas, pelo nome usado no arquivo do modelo. Evita carregar
// a mesma imagem duas vezes quando várias partes usam a mesma textura.
using TextureCache = std::map<std::string, std::shared_ptr<Texture>>;

glm::vec3 toGlm(const aiVector3D& v) {
    return glm::vec3(v.x, v.y, v.z);
}

// Pasta onde o arquivo está ("assets/models/vaca.glb" -> "assets/models").
std::string directoryOf(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? "." : path.substr(0, slash);
}

// Só o nome do arquivo, sem as pastas ("C:\\modelos\\pele.png" -> "pele.png").
std::string fileNameOf(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

// Cor do material. O glTF chama de "base color"; FBX e OBJ, de "diffuse".
glm::vec3 readMaterialColor(const aiMaterial* material) {
    aiColor4D color(1.0f, 1.0f, 1.0f, 1.0f);
    if (material->Get(AI_MATKEY_BASE_COLOR, color) != AI_SUCCESS) {
        material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
    }
    return glm::vec3(color.r, color.g, color.b);
}

// Textura de cor do material, ou nullptr se ele não tiver (ou se ela não abrir).
std::shared_ptr<Texture> readMaterialTexture(const aiScene* scene, const aiMaterial* material,
                                             const std::string& modelDir, TextureCache& cache) {
    aiString aiPath;
    if (material->GetTexture(aiTextureType_BASE_COLOR, 0, &aiPath) != AI_SUCCESS &&
        material->GetTexture(aiTextureType_DIFFUSE, 0, &aiPath) != AI_SUCCESS) {
        return nullptr;
    }
    std::string name = aiPath.C_Str();
    if (cache.count(name)) {
        return cache[name];
    }

    auto texture = std::make_shared<Texture>();
    bool loaded = false;
    if (const aiTexture* embedded = scene->GetEmbeddedTexture(name.c_str())) {
        // Textura embutida no próprio arquivo (comum em .glb). mHeight == 0
        // indica uma imagem comprimida (PNG/JPG) com mWidth bytes.
        if (embedded->mHeight == 0) {
            loaded = texture->loadFromMemory(reinterpret_cast<const unsigned char*>(embedded->pcData),
                                             static_cast<int>(embedded->mWidth));
        }
    } else {
        // Arquivo separado: primeiro o caminho relativo ao modelo; depois só o
        // nome do arquivo, porque FBX às vezes guarda o caminho completo do
        // computador de quem criou o modelo.
        loaded = texture->loadFromFile(modelDir + "/" + name) ||
                 texture->loadFromFile(modelDir + "/" + fileNameOf(name));
    }

    if (!loaded) {
        std::fprintf(stderr, "Aviso: textura %s não encontrada; usando só a cor do material.\n",
                     name.c_str());
        texture = nullptr;
    }
    cache[name] = texture;
    return texture;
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
