#include "render/AssimpMaterial.h"

#include <assimp/scene.h>

#include <cstdio>

#include "render/Texture.h"

namespace {

// Só o nome do arquivo, sem as pastas ("C:\\modelos\\pele.png" -> "pele.png").
std::string fileNameOf(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

}  // namespace

std::string directoryOf(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    return slash == std::string::npos ? "." : path.substr(0, slash);
}

glm::vec3 readMaterialColor(const aiMaterial* material) {
    aiColor4D color(1.0f, 1.0f, 1.0f, 1.0f);
    if (material->Get(AI_MATKEY_BASE_COLOR, color) != AI_SUCCESS) {
        material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
    }
    return glm::vec3(color.r, color.g, color.b);
}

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
