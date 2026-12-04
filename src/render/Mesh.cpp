#include "render/Mesh.h"

#include <glad/gl.h>

#include <cstddef>

namespace {

// Explica ao OpenGL onde um atributo está dentro de Vertex:
// "location" no shader, quantos floats tem e a distância desde o início do Vertex.
void setVertexAttribute(unsigned int location, int floatCount, std::size_t offset) {
    glEnableVertexAttribArray(location);
    glVertexAttribPointer(location, floatCount, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offset));
}

}  // namespace

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
    : indexCount_(static_cast<int>(indices.size())) {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    // Tudo o que for configurado com o VAO ligado fica guardado nele;
    // para desenhar depois, basta ligar o VAO de novo.
    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(),
                 GL_STATIC_DRAW);

    setVertexAttribute(0, 3, offsetof(Vertex, position));
    setVertexAttribute(1, 3, offsetof(Vertex, normal));
    setVertexAttribute(2, 2, offsetof(Vertex, texCoord));
    setVertexAttribute(3, 3, offsetof(Vertex, color));

    glBindVertexArray(0);
}

Mesh::Mesh(Mesh&& other) noexcept
    : vao_(other.vao_), vbo_(other.vbo_), ebo_(other.ebo_), indexCount_(other.indexCount_) {
    // O objeto antigo fica vazio (ids 0) para o destrutor dele não apagar os buffers.
    other.vao_ = 0;
    other.vbo_ = 0;
    other.ebo_ = 0;
    other.indexCount_ = 0;
}

Mesh::~Mesh() {
    // Apagar o id 0 não faz nada, então uma malha movida pode ser destruída sem problema.
    glDeleteBuffers(1, &ebo_);
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void Mesh::draw() const {
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

Mesh Mesh::createPlane(float size, float textureTile) {
    float half = size / 2.0f;
    // Coordenadas de textura acima de 1 fazem a imagem se repetir (GL_REPEAT).
    float uvMax = size / textureTile;
    glm::vec3 up(0.0f, 1.0f, 0.0f);

    // Os 4 cantos, em ordem anti-horária vistos de cima.
    std::vector<Vertex> vertices = {
        {{-half, 0.0f, half}, up, {0.0f, 0.0f}},
        {{half, 0.0f, half}, up, {uvMax, 0.0f}},
        {{half, 0.0f, -half}, up, {uvMax, uvMax}},
        {{-half, 0.0f, -half}, up, {0.0f, uvMax}},
    };
    // Dois triângulos formam o quadrado.
    std::vector<unsigned int> indices = {0, 1, 2, 2, 3, 0};

    return Mesh(vertices, indices);
}

Mesh Mesh::createCube() {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    // Acrescenta uma face quadrada. Os cantos vêm em ordem anti-horária vistos
    // de fora do cubo. shade escurece a face: enquanto não há iluminação
    // (etapa 5), faces com tons diferentes deixam ver que é um cubo.
    auto addFace = [&](const glm::vec3& normal, const glm::vec3 (&corners)[4], float shade) {
        unsigned int first = static_cast<unsigned int>(vertices.size());
        const glm::vec2 uvs[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
        for (int i = 0; i < 4; i++) {
            vertices.push_back({corners[i], normal, uvs[i], glm::vec3(shade)});
        }
        indices.insert(indices.end(), {first, first + 1, first + 2, first + 2, first + 3, first});
    };

    const float h = 0.5f;  // metade do lado
    addFace({0, 1, 0}, {{-h, 1, h}, {h, 1, h}, {h, 1, -h}, {-h, 1, -h}}, 1.0f);      // cima
    addFace({0, -1, 0}, {{-h, 0, -h}, {h, 0, -h}, {h, 0, h}, {-h, 0, h}}, 0.5f);     // baixo
    addFace({0, 0, 1}, {{-h, 0, h}, {h, 0, h}, {h, 1, h}, {-h, 1, h}}, 0.8f);        // frente (+Z)
    addFace({0, 0, -1}, {{h, 0, -h}, {-h, 0, -h}, {-h, 1, -h}, {h, 1, -h}}, 0.8f);   // trás (-Z)
    addFace({1, 0, 0}, {{h, 0, h}, {h, 0, -h}, {h, 1, -h}, {h, 1, h}}, 0.65f);       // direita (+X)
    addFace({-1, 0, 0}, {{-h, 0, -h}, {-h, 0, h}, {-h, 1, h}, {-h, 1, -h}}, 0.65f);  // esquerda (-X)

    return Mesh(vertices, indices);
}
