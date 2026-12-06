#pragma once

#include <glm/vec3.hpp>

#include <map>
#include <memory>
#include <string>

struct aiMaterial;
struct aiScene;
class Texture;

// Leitura de materiais do Assimp, usada por Model e por SkinnedModel.

// Texturas já lidas, pelo nome usado no arquivo do modelo. Evita carregar
// a mesma imagem duas vezes quando várias partes usam a mesma textura.
using TextureCache = std::map<std::string, std::shared_ptr<Texture>>;

// Pasta onde o arquivo está ("assets/models/vaca.glb" -> "assets/models").
std::string directoryOf(const std::string& path);

// Cor do material. O glTF chama de "base color"; FBX e OBJ, de "diffuse".
glm::vec3 readMaterialColor(const aiMaterial* material);

// Textura de cor do material, ou nullptr se ele não tiver (ou se ela não abrir).
std::shared_ptr<Texture> readMaterialTexture(const aiScene* scene, const aiMaterial* material,
                                             const std::string& modelDir, TextureCache& cache);
