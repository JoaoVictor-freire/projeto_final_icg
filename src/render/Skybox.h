#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <string>

#include "render/Mesh.h"
#include "render/Texture.h"

// Céu: uma esfera desenhada em volta da câmera, pintada com uma foto
// panorâmica de 360° (formato equirretangular, como os HDRIs da Poly Haven).
class Skybox {
public:
    // Se a imagem faltar, avisa no console; o céu fica só com a cor de fundo.
    explicit Skybox(const std::string& imagePath);

    // Desenha o céu sem escrita no buffer de profundidade.
    // skyTint multiplica a cor da foto (escurece no pôr do sol e à noite).
    void draw(const glm::mat4& view, const glm::mat4& projection,
              const glm::vec3& skyTint = glm::vec3(1.0f)) const;

private:
    Mesh sphere_;
    Texture texture_;
    bool loaded_ = false;
};
