#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <vector>

// Vértice de uma malha animada: os campos de Vertex (Mesh.h) mais os ossos.
// A ordem dos campos é a dos atributos layout(location = 0..5) em skinned.vert.
struct SkinnedVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
    glm::vec3 color{1.0f};
    glm::ivec4 boneIds{-1};       // até 4 ossos; -1 = posição sem uso
    glm::vec4 boneWeights{0.0f};  // peso de cada osso (somam 1)
};

// Malha de triângulos com ossos, guardada na placa de vídeo (VAO + VBO + EBO).
class SkinnedMesh {
public:
    SkinnedMesh(const std::vector<SkinnedVertex>& vertices, const std::vector<unsigned int>& indices);
    ~SkinnedMesh();

    SkinnedMesh(const SkinnedMesh&) = delete;
    SkinnedMesh& operator=(const SkinnedMesh&) = delete;
    SkinnedMesh(SkinnedMesh&& other) noexcept;

    void draw() const;

private:
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    unsigned int ebo_ = 0;
    int indexCount_ = 0;
};
