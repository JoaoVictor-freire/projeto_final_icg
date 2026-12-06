#pragma once

#include <glm/vec2.hpp>

#include <random>
#include <vector>

enum class AnimalState {
    Idle,      // parado
    Walk,      // andando (passeio, etapa 8)
    Reacting,  // reagindo à interação: vira para a câmera e pula
};

// Parâmetros do passeio autônomo no plano XZ.
struct WanderConfig {
    float radius;
    float walkSpeed;
    float turnSpeed;
    float idleMinSeconds;
    float idleMaxSeconds;
    float arrivalDistance;
};

// Estado do passeio de um animal: centro de origem, destino atual e tempo de pausa.
struct WanderState {
    glm::vec2 home{0.0f};
    glm::vec2 target{0.0f};
    float idleTimer = 0.0f;
};

// Escolhe um ponto dentro do círculo (center, radius) a partir de dois números
// em [0, 1]. Usar a raiz quadrada de unitRadiusSq distribui os pontos de forma
// uniforme pela área do disco, sem aglomerar no centro.
glm::vec2 pickPointInCircle(const glm::vec2& center, float radius, float unitAngle,
                            float unitRadiusSq);

glm::vec2 pickRandomPointInCircle(const glm::vec2& center, float radius, std::mt19937& rng);

float pickIdleDuration(float minSeconds, float maxSeconds, std::mt19937& rng);

// Avança um passo do passeio no plano XZ. Não mexe em nada durante Reacting.
void stepWander(AnimalState& state, glm::vec2& positionXZ, float& rotationY, WanderState& wander,
                const WanderConfig& config, float deltaTime, std::mt19937& rng);

// Afasta animais sobrepostos no plano XZ mantendo cada um dentro de maxRadius
// da sua posição de origem (home).
void separatePositions(std::vector<glm::vec2>& positions, const std::vector<float>& radii,
                       const std::vector<glm::vec2>& homes, float maxRadius);
