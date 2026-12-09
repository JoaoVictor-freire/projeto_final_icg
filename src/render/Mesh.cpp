#include "render/Mesh.h"

#include "render/GL.h"

#include <cstddef>

Mesh::Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices)
    : vertices_(vertices), indices_(indices) {}

void Mesh::draw() const {
    if (vertices_.empty() || indices_.empty()) {
        return;
    }

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &vertices_[0].position);
    glNormalPointer(GL_FLOAT, sizeof(Vertex), &vertices_[0].normal);
    glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex), &vertices_[0].texCoord);
    glColorPointer(3, GL_FLOAT, sizeof(Vertex), &vertices_[0].color);

    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT,
                   indices_.data());

    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void Mesh::drawUnlitTextured() const {
    if (vertices_.empty() || indices_.empty()) {
        return;
    }

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &vertices_[0].position);
    glTexCoordPointer(2, GL_FLOAT, sizeof(Vertex), &vertices_[0].texCoord);

    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT,
                   indices_.data());

    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void Mesh::drawGeometry() const {
    if (vertices_.empty() || indices_.empty()) {
        return;
    }

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, sizeof(Vertex), &vertices_[0].position);

    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT,
                   indices_.data());

    glDisableClientState(GL_VERTEX_ARRAY);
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

Mesh Mesh::createGridPlane(float size, float textureTile, int divisions) {
    if (divisions < 1) {
        divisions = 1;
    }

    float half = size / 2.0f;
    float uvMax = size / textureTile;
    glm::vec3 up(0.0f, 1.0f, 0.0f);
    glm::vec3 white(1.0f, 1.0f, 1.0f);

    int rowSize = divisions + 1;
    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<std::size_t>(rowSize) * static_cast<std::size_t>(rowSize));

    for (int iz = 0; iz <= divisions; iz++) {
        float fz = static_cast<float>(iz) / static_cast<float>(divisions);
        float z = half - fz * size;
        float v = fz * uvMax;
        for (int ix = 0; ix <= divisions; ix++) {
            float fx = static_cast<float>(ix) / static_cast<float>(divisions);
            float x = -half + fx * size;
            float u = fx * uvMax;
            vertices.push_back({{x, 0.0f, z}, up, {u, v}, white});
        }
    }

    // Cada célula gera dois triângulos em ordem anti-horária vistos de cima (+Y).
    std::vector<unsigned int> indices;
    indices.reserve(static_cast<std::size_t>(divisions) * static_cast<std::size_t>(divisions) * 6);
    for (int iz = 0; iz < divisions; iz++) {
        for (int ix = 0; ix < divisions; ix++) {
            unsigned int i00 = static_cast<unsigned int>(iz * rowSize + ix);
            unsigned int i10 = i00 + 1;
            unsigned int i01 = static_cast<unsigned int>((iz + 1) * rowSize + ix);
            unsigned int i11 = i01 + 1;
            indices.insert(indices.end(), {i00, i10, i11, i11, i01, i00});
        }
    }

    return Mesh(vertices, indices);
}

Mesh Mesh::createCube() {
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    // Acrescenta uma face quadrada. Os cantos vêm em ordem anti-horária vistos
    // de fora do cubo; a normal é a mesma nos 4 cantos (face lisa).
    auto addFace = [&](const glm::vec3& normal, const glm::vec3 (&corners)[4]) {
        unsigned int first = static_cast<unsigned int>(vertices.size());
        const glm::vec2 uvs[4] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
        for (int i = 0; i < 4; i++) {
            vertices.push_back({corners[i], normal, uvs[i]});
        }
        indices.insert(indices.end(), {first, first + 1, first + 2, first + 2, first + 3, first});
    };

    const float h = 0.5f;  // metade do lado
    addFace({0, 1, 0}, {{-h, 1, h}, {h, 1, h}, {h, 1, -h}, {-h, 1, -h}});      // cima
    addFace({0, -1, 0}, {{-h, 0, -h}, {h, 0, -h}, {h, 0, h}, {-h, 0, h}});     // baixo
    addFace({0, 0, 1}, {{-h, 0, h}, {h, 0, h}, {h, 1, h}, {-h, 1, h}});        // frente (+Z)
    addFace({0, 0, -1}, {{h, 0, -h}, {-h, 0, -h}, {-h, 1, -h}, {h, 1, -h}});   // trás (-Z)
    addFace({1, 0, 0}, {{h, 0, h}, {h, 0, -h}, {h, 1, -h}, {h, 1, h}});        // direita (+X)
    addFace({-1, 0, 0}, {{-h, 0, -h}, {-h, 0, h}, {-h, 1, h}, {-h, 1, -h}});   // esquerda (-X)

    return Mesh(vertices, indices);
}
