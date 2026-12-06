#pragma once

#include <glm/vec3.hpp>

#include <memory>
#include <string>
#include <vector>

#include "render/Mesh.h"

class Shader;
class Texture;

// Modelo 3D lido de um arquivo (glTF/GLB, FBX ou OBJ) com o Assimp.
// É formado por partes; cada parte tem uma malha e um material
// (cor e, quando houver, textura).
class Model {
public:
    // Carrega o arquivo. Se ele faltar ou não puder ser lido, avisa no
    // console e usa um cubo no lugar, para o programa continuar rodando.
    explicit Model(const std::string& path);

    // Desenha todas as partes. O shader já deve estar ativo, com as matrizes
    // uModel, uView e uProjection definidas.
    void draw(const Shader& shader) const;

    // Desenha várias instâncias de todas as partes usando o VBO de matrizes de modelo.
    void drawInstanced(const Shader& shader, unsigned int instanceVbo, int instanceCount) const;

    // Só os triângulos, sem material nem textura: usado no passo de sombra,
    // em que apenas a profundidade importa.
    void drawGeometry() const;

    // Versão instanciada do passo de sombra, sem configurar material nem textura.
    void drawGeometryInstanced(unsigned int instanceVbo, int instanceCount) const;

    // false quando o arquivo não foi carregado e o modelo é o cubo substituto.
    bool isLoaded() const { return loaded_; }

    // Caixa que envolve o modelo, nas coordenadas do arquivo. Serve para
    // saber o tamanho dele e escolher a escala.
    const glm::vec3& boundsMin() const { return boundsMin_; }
    const glm::vec3& boundsMax() const { return boundsMax_; }

private:
    struct Part {
        Mesh mesh;
        glm::vec3 color;                   // cor do material
        std::shared_ptr<Texture> texture;  // nullptr quando o material não tem textura
    };

    bool loadFromFile(const std::string& path);
    void createFallbackCube();

    std::vector<Part> parts_;
    bool loaded_ = false;
    glm::vec3 boundsMin_{0.0f};
    glm::vec3 boundsMax_{0.0f};
};
