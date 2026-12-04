#pragma once

#include <glm/vec2.hpp>

#include <vector>

// Colisão simplificada no plano XZ (o chão visto de cima). Os obstáculos são
// círculos; nos vetores 2D abaixo, x é o X do mundo e y é o Z do mundo.
struct Circle {
    glm::vec2 center;
    float radius;
};

// Cobre um retângulo (a "pegada" de um objeto visto de cima) com círculos
// enfileirados ao longo do lado maior. Objetos compridos, como cercas e
// prédios, ficam com vários círculos; o raio nunca é menor que minRadius.
std::vector<Circle> circlesForRectangle(const glm::vec2& min, const glm::vec2& max, float minRadius);

// Empurra um círculo que se move (a câmera) para fora dos obstáculos.
// Como o empurrão é na direção do centro do obstáculo, quem anda contra
// uma parede desliza ao longo dela.
glm::vec2 pushOutOfCircles(glm::vec2 position, float radius, const std::vector<Circle>& obstacles);

// Mantém um círculo dentro do terreno quadrado de lado terrainSize,
// centrado na origem.
glm::vec2 clampToTerrain(const glm::vec2& position, float radius, float terrainSize);
