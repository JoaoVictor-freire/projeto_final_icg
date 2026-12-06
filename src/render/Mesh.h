#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <vector>

// Dados de um vértice. A ordem dos campos é a mesma dos atributos
// layout(location = 0..3) nos shaders.
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;       // direção para fora da superfície (usada na iluminação)
    glm::vec2 texCoord;     // coordenada na textura (u, v)
    glm::vec3 color{1.0f};  // cor por vértice; branco não altera a cor final
};

// Malha de triângulos guardada na placa de vídeo (VAO + VBO + EBO).
class Mesh {
public:
    // indices: cada 3 números formam um triângulo, apontando para posições em vertices.
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh();

    // A malha é dona dos buffers na placa de vídeo: não pode ser copiada,
    // mas pode ser movida (necessário para guardá-la em um std::vector).
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;

    void draw() const;
    void drawInstanced(unsigned int instanceVbo, int instanceCount) const;

    // Quadrado deitado no plano XZ, centrado na origem e virado para cima.
    // size: lado do quadrado. textureTile: a textura se repete a cada textureTile unidades.
    static Mesh createPlane(float size, float textureTile);

    // Cubo de lado 1, centrado em X e Z, com a base em y = 0 (apoiado no chão).
    // Usado no lugar de modelos que não foram encontrados.
    static Mesh createCube();

private:
    unsigned int vao_ = 0;  // guarda a configuração dos atributos
    unsigned int vbo_ = 0;  // buffer com os vértices
    unsigned int ebo_ = 0;  // buffer com os índices
    int indexCount_ = 0;
};
