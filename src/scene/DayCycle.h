#pragma once

#include <glm/vec3.hpp>

// Ciclo dia / pôr do sol / noite (Aulas 09 e 11). Sem OpenGL, por isso é testado.
//
// O sol gira num plano vertical: o azimute (direção no chão) é o de
// config::kSunDirection e só a elevação muda. Todas as cores saem de
// s = sin(elevação): s = 1 no zênite, s = 0 no horizonte, s < 0 à noite.
struct SunLighting {
    glm::vec3 direction;      // aponta PARA o sol (unitário)
    glm::vec3 sunColor;       // cor x intensidade da luz direcional (0 à noite)
    glm::vec3 skyAmbient;     // ambiente vindo de cima
    glm::vec3 groundAmbient;  // ambiente vindo de baixo
    glm::vec3 fogColor;       // cor da neblina, em valores lineares
    glm::vec3 skyTint;        // multiplica a foto do céu (1 = sem mudança)
    float shadowStrength;     // 0 = sem sombra, 1 = sombra cheia
};

// Elevação inicial (radianos) que reproduz exatamente config::kSunDirection.
float initialSunElevation();

// Direção para o sol com a elevação dada, mantendo o azimute de config::kSunDirection.
glm::vec3 sunDirectionForElevation(float elevation);

// Calcula toda a iluminação a partir da elevação do sol (radianos).
SunLighting computeSunLighting(float elevation);
