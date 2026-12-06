#include "render/Skybox.h"

#include <glad/gl.h>

#include <cstdio>
#include <vector>

#include "core/Paths.h"

namespace {

// Cubo de lado 2 centrado na origem. Só a posição importa: no shader, a
// posição de cada ponto do cubo é a direção em que a câmera está olhando.
Mesh createSkyCube() {
    std::vector<Vertex> vertices;
    for (int i = 0; i < 8; i++) {
        Vertex vertex;
        vertex.position = glm::vec3((i & 1) ? 1.0f : -1.0f, (i & 2) ? 1.0f : -1.0f,
                                    (i & 4) ? 1.0f : -1.0f);
        vertex.normal = glm::vec3(0.0f);
        vertex.texCoord = glm::vec2(0.0f);
        vertices.push_back(vertex);
    }
    // Dois triângulos por face (os números são os cantos acima).
    std::vector<unsigned int> indices = {
        0, 1, 3, 3, 2, 0,  // z = -1
        4, 6, 7, 7, 5, 4,  // z = +1
        0, 2, 6, 6, 4, 0,  // x = -1
        1, 5, 7, 7, 3, 1,  // x = +1
        0, 4, 5, 5, 1, 0,  // y = -1
        2, 3, 7, 7, 6, 2,  // y = +1
    };
    return Mesh(vertices, indices);
}

}  // namespace

Skybox::Skybox(const std::string& imagePath)
    : shader_(projectPath("shaders/skybox.vert"), projectPath("shaders/skybox.frag")),
      cube_(createSkyCube()) {
    loaded_ = texture_.loadFromFile(imagePath);
    if (!loaded_) {
        std::fprintf(stderr, "Aviso: imagem do céu não encontrada em %s; usando só a cor de fundo.\n",
                     imagePath.c_str());
    }
}

void Skybox::draw(const glm::mat4& view, const glm::mat4& projection,
                  const glm::vec3& skyTint) const {
    if (!loaded_) {
        return;
    }
    shader_.use();
    // Tira a translação da matriz de visão (fica só a rotação): o céu anda
    // junto com a câmera e por isso parece infinitamente longe.
    shader_.setMat4("uView", glm::mat4(glm::mat3(view)));
    shader_.setMat4("uProjection", projection);
    shader_.setInt("uSky", 0);
    shader_.setVec3("uSkyTint", skyTint);
    texture_.bind(0);

    // O shader põe o céu na profundidade máxima (1.0). LEQUAL deixa ele
    // aparecer só onde nada foi desenhado antes.
    glDepthFunc(GL_LEQUAL);
    cube_.draw();
    glDepthFunc(GL_LESS);
}
