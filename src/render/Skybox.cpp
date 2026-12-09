#include "render/Skybox.h"

#include "render/GL.h"

#include <glm/common.hpp>
#include <glm/exponential.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <cstdio>
#include <vector>

namespace {

// Esfera UV centrada na origem, vista por dentro. O mapeamento (u, v) segue a
// projeção equirretangular usada nas fotos panorâmicas de 360° da Poly Haven.
Mesh createSkySphere(int slices = 48, int stacks = 24, float radius = 10.0f) {
    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<std::size_t>((stacks + 1) * (slices + 1)));

    const float pi = glm::pi<float>();
    const float twoPi = glm::two_pi<float>();

    for (int lat = 0; lat <= stacks; lat++) {
        float v = static_cast<float>(lat) / static_cast<float>(stacks);
        float phi = (v - 0.5f) * pi;
        float y = std::sin(phi);
        float r = std::cos(phi);

        for (int lon = 0; lon <= slices; lon++) {
            float u = static_cast<float>(lon) / static_cast<float>(slices);
            float theta = (u - 0.5f) * twoPi;
            float x = r * std::cos(theta);
            float z = r * std::sin(theta);

            Vertex vertex;
            vertex.position = glm::vec3(x, y, z) * radius;
            vertex.normal = glm::vec3(0.0f);
            vertex.texCoord = glm::vec2(u, v);
            vertices.push_back(vertex);
        }
    }

    std::vector<unsigned int> indices;
    indices.reserve(static_cast<std::size_t>(stacks * slices * 6));
    const int cols = slices + 1;
    for (int lat = 0; lat < stacks; lat++) {
        for (int lon = 0; lon < slices; lon++) {
            unsigned int i0 = static_cast<unsigned int>(lat * cols + lon);
            unsigned int i1 = i0 + 1;
            unsigned int i2 = i0 + static_cast<unsigned int>(cols);
            unsigned int i3 = i2 + 1;

            // Triângulos orientados para quem olha de dentro da esfera.
            indices.push_back(i0);
            indices.push_back(i1);
            indices.push_back(i3);
            indices.push_back(i3);
            indices.push_back(i2);
            indices.push_back(i0);
        }
    }

    return Mesh(vertices, indices);
}

}  // namespace

Skybox::Skybox(const std::string& imagePath) : sphere_(createSkySphere()) {
    loaded_ = texture_.loadFromFile(imagePath, false);
    if (loaded_) {
        texture_.bind();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        std::fprintf(stderr, "Aviso: imagem do céu não encontrada em %s; usando só a cor de fundo.\n",
                     imagePath.c_str());
    }
}

void Skybox::draw(const glm::mat4& view, const glm::mat4& projection,
                  const glm::vec3& skyTint) const {
    if (!loaded_) {
        return;
    }

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_TEXTURE_2D);
    texture_.bind();

    glm::vec3 tint = glm::pow(glm::max(skyTint, glm::vec3(0.0f)), glm::vec3(1.0f / 2.2f));
    glColor3f(tint.r, tint.g, tint.b);

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(glm::value_ptr(projection));

    // Tira a translação da matriz de visão (fica só a rotação): o céu anda
    // junto com a câmera e por isso parece infinitamente longe.
    glm::mat4 skyView = glm::mat4(glm::mat3(view));
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(glm::value_ptr(skyView));

    sphere_.drawUnlitTextured();

    glColor3f(1.0f, 1.0f, 1.0f);
    glDisable(GL_TEXTURE_2D);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}
