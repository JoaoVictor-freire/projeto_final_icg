#pragma once

#include <glm/vec2.hpp>

#include <vector>

// Contas da interação com os animais, feitas no plano XZ (o chão visto de
// cima). Nos vetores 2D, x é o X do mundo e y é o Z do mundo.

// Escolhe o animal da interação: o mais próximo da câmera entre os que estão
// a até maxDistance e a até maxAngleDegrees da direção da mira (medido no
// chão, só para os lados). Retorna o índice em positions, ou -1 se nenhum serve.
int chooseInteractionTarget(const std::vector<glm::vec2>& positions,
                            const glm::vec2& cameraPosition, const glm::vec2& cameraForward,
                            float maxDistance, float maxAngleDegrees);

// Giro em Y (graus) que faz um modelo em "from", que olha para +Z quando não
// está girado, olhar para o ponto "to".
float yawTowards(const glm::vec2& from, const glm::vec2& to);

// Aproxima o ângulo current do ângulo target (graus) em no máximo maxStep
// graus, pelo lado mais curto. Usado para o animal virar aos poucos.
float turnTowards(float current, float target, float maxStep);
