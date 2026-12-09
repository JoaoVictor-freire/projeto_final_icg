#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include <vector>

// Vértice de uma malha animada: os campos de Vertex (Mesh.h) mais os ossos.
struct SkinnedVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
    glm::vec3 color{1.0f};
    glm::ivec4 boneIds{-1};       // até 4 ossos; -1 = posição sem uso
    glm::vec4 boneWeights{0.0f};  // peso de cada osso (somam 1)
};

// Malha de triângulos com esqueleto, deformada na CPU (skinning) a cada quadro
// e desenhada com client vertex arrays no OpenGL 2.1.
class SkinnedMesh {
public:
    SkinnedMesh(const std::vector<SkinnedVertex>& vertices, const std::vector<unsigned int>& indices);
    ~SkinnedMesh() = default;

    SkinnedMesh(const SkinnedMesh&) = delete;
    SkinnedMesh& operator=(const SkinnedMesh&) = delete;
    SkinnedMesh(SkinnedMesh&& other) noexcept = default;
    SkinnedMesh& operator=(SkinnedMesh&& other) noexcept = default;

    // Aplica as matrizes dos ossos aos vértices e desenha com iluminação e textura.
    void draw(const std::vector<glm::mat4>& boneMatrices) const;

    // Aplica as matrizes dos ossos apenas às posições e desenha só a geometria
    // (usado na projeção de sombras planas).
    void drawGeometry(const std::vector<glm::mat4>& boneMatrices) const;

private:
    void computeSkinning(const std::vector<glm::mat4>& boneMatrices, bool computeNormals) const;

    std::vector<SkinnedVertex> vertices_;
    std::vector<unsigned int> indices_;
    // Buffers reutilizados entre quadros para evitar alocações de heap no loop principal.
    mutable std::vector<glm::vec3> skinnedPositions_;
    mutable std::vector<glm::vec3> skinnedNormals_;
};
