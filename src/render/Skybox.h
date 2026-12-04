#pragma once

#include <glm/mat4x4.hpp>

#include <string>

#include "render/Mesh.h"
#include "render/Shader.h"
#include "render/Texture.h"

// Céu: um cubo desenhado em volta da câmera, pintado com uma foto
// panorâmica de 360° (formato equirretangular, como os HDRIs da Poly Haven).
class Skybox {
public:
    // Se a imagem faltar, avisa no console; o céu fica só com a cor de fundo.
    explicit Skybox(const std::string& imagePath);

    // Desenha o céu. Deve ser chamado depois de todo o resto da cena.
    void draw(const glm::mat4& view, const glm::mat4& projection) const;

private:
    Shader shader_;
    Mesh cube_;
    Texture texture_;
    bool loaded_ = false;
};
