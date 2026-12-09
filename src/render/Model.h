#pragma once

#include <glm/vec3.hpp>

#include <memory>
#include <string>
#include <vector>

#include "render/Mesh.h"

class Texture;

// Modelo 3D lido de um arquivo (glTF/GLB, FBX ou OBJ) com o Assimp.
// É formado por partes; cada parte tem uma malha e um material
// (cor aplicada nos vértices e, quando houver, textura).
class Model {
public:
    // Carrega o arquivo. Se ele faltar ou não puder ser lido, avisa no
    // console e usa um cubo no lugar, para o programa continuar rodando.
    explicit Model(const std::string& path);

    // Desenha todas as partes usando a matriz GL_MODELVIEW atual.
    void draw() const;

    // Só os triângulos, sem material nem textura: usado na projeção de sombras.
    void drawGeometry() const;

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
