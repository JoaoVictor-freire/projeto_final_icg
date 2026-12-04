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

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;

    // Quadrado deitado no plano XZ, centrado na origem e virado para cima.
    // size: lado do quadrado. textureTile: a textura se repete a cada textureTile unidades.
    static Mesh createPlane(float size, float textureTile);

private:
    unsigned int vao_ = 0;  // guarda a configuração dos atributos
    unsigned int vbo_ = 0;  // buffer com os vértices
    unsigned int ebo_ = 0;  // buffer com os índices
    int indexCount_ = 0;
};
