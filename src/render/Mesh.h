#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <vector>

// Dados de um vértice enviado ao pipeline fixo via vertex arrays.
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;       // direção para fora da superfície (usada na iluminação)
    glm::vec2 texCoord;     // coordenada na textura (u, v)
    glm::vec3 color{1.0f};  // cor por vértice; branco não altera a cor final
};

// Malha de triângulos mantida na memória (CPU) e desenhada com client vertex arrays
// (glVertexPointer, glNormalPointer, glTexCoordPointer, glColorPointer e glDrawElements).
class Mesh {
public:
    // indices: cada 3 números formam um triângulo, apontando para posições em vertices.
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh() = default;

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept = default;
    Mesh& operator=(Mesh&& other) noexcept = default;

    // Desenha com posição, normal, coordenada de textura e cor por vértice.
    void draw() const;

    // Desenha só posição e coordenada de textura (sem normais nem array de cores),
    // usado pelo céu para que glColor3f controle a tonalidade.
    void drawUnlitTextured() const;

    // Desenha apenas as posições dos triângulos (sem normais, UV nem cor),
    // usado na projeção de sombras planas no chão.
    void drawGeometry() const;

    // Quadrado deitado no plano XZ, centrado na origem e virado para cima.
    // size: lado do quadrado. textureTile: a textura se repete a cada textureTile unidades.
    static Mesh createPlane(float size, float textureTile);

    // Plano subdividido em uma grade de divisions x divisions células no plano XZ.
    // Como a iluminação do pipeline fixo é por vértice (Gouraud), a grade permite
    // que a lanterna e os lampiões iluminem o chão com precisão.
    static Mesh createGridPlane(float size, float textureTile, int divisions);

    // Cubo de lado 1, centrado em X e Z, com a base em y = 0 (apoiado no chão).
    // Usado no lugar de modelos que não foram encontrados.
    static Mesh createCube();

private:
    std::vector<Vertex> vertices_;
    std::vector<unsigned int> indices_;
};
