// Testes da lógica que não depende de janela nem de OpenGL.
// Rodar: cmake --build build && ctest --test-dir build --output-on-failure

#include <glm/geometric.hpp>

#include <cmath>
#include <cstdio>
#include <random>

#include "scene/Collision.h"
#include "scene/Interaction.h"
#include "scene/Wander.h"

namespace {

int failures = 0;

// Confere uma condição e mostra a linha do teste que falhou.
void check(bool condition, const char* description, int line) {
    if (!condition) {
        std::printf("FALHOU (linha %d): %s\n", line, description);
        failures++;
    }
}
#define CHECK(condition) check((condition), #condition, __LINE__)

bool near(float a, float b, float tolerance = 1e-3f) {
    return std::fabs(a - b) < tolerance;
}

void testPushOut() {
    std::vector<Circle> obstacles = {{glm::vec2(0.0f, 0.0f), 1.0f}};

    // Dentro do obstáculo: sai pelo lado mais próximo e fica encostado.
    glm::vec2 pushed = pushOutOfCircles(glm::vec2(0.5f, 0.0f), 0.3f, obstacles);
    CHECK(near(pushed.x, 1.3f) && near(pushed.y, 0.0f));

    // Longe do obstáculo: não muda.
    glm::vec2 free = pushOutOfCircles(glm::vec2(3.0f, 2.0f), 0.3f, obstacles);
    CHECK(near(free.x, 3.0f) && near(free.y, 2.0f));

    // Exatamente no centro também sai (para algum lado).
    glm::vec2 center = pushOutOfCircles(glm::vec2(0.0f, 0.0f), 0.3f, obstacles);
    CHECK(near(glm::length(center), 1.3f));
}

void testFenceHasNoGaps() {
    // Cerca de 2.37 x 0.09 (como a do curral) deitada no eixo X.
    std::vector<Circle> fence =
        circlesForRectangle(glm::vec2(-1.185f, -0.045f), glm::vec2(1.185f, 0.045f), 0.25f);
    CHECK(fence.size() == 5);
    CHECK(near(fence.front().center.x, -0.935f) && near(fence.back().center.x, 0.935f));

    // Andar de frente contra a cerca, em passos de 0.1 como no jogo, a partir
    // de vários pontos ao longo dela: a câmera nunca passa para o outro lado.
    // (Perto das pontas de um pedaço isolado, contornar a ponta é o certo.)
    for (float x = -0.9f; x <= 0.9f; x += 0.1f) {
        glm::vec2 position(x, 1.0f);
        for (int step = 0; step < 30; step++) {
            position.y -= 0.1f;
            position = pushOutOfCircles(position, 0.3f, fence);
        }
        CHECK(position.y > 0.3f);
    }

    // Dois pedaços lado a lado, como no curral: a junção também não tem fresta.
    std::vector<Circle> twoFences = fence;
    for (const Circle& circle : fence) {
        twoFences.push_back({circle.center + glm::vec2(2.37f, 0.0f), circle.radius});
    }
    for (float x = 0.5f; x <= 1.9f; x += 0.05f) {
        glm::vec2 position(x, 1.0f);
        for (int step = 0; step < 30; step++) {
            position.y -= 0.1f;
            position = pushOutOfCircles(position, 0.3f, twoFences);
        }
        CHECK(position.y > 0.3f);
    }
}

void testWideBuilding() {
    // Prédio de 14 x 10: dois círculos de raio 5 ao longo do lado de 14.
    std::vector<Circle> barn =
        circlesForRectangle(glm::vec2(-7.0f, -5.0f), glm::vec2(7.0f, 5.0f), 0.25f);
    CHECK(barn.size() == 2);
    CHECK(near(barn[0].radius, 5.0f));
    CHECK(near(barn[0].center.x, -2.0f) && near(barn[1].center.x, 2.0f));
}

void testTerrainLimits() {
    glm::vec2 outside = clampToTerrain(glm::vec2(60.0f, -70.0f), 0.3f, 100.0f);
    CHECK(near(outside.x, 49.7f) && near(outside.y, -49.7f));

    glm::vec2 inside = clampToTerrain(glm::vec2(10.0f, -5.0f), 0.3f, 100.0f);
    CHECK(near(inside.x, 10.0f) && near(inside.y, -5.0f));
}

void testInteractionTarget() {
    // Câmera na origem olhando para -Z (como no começo do jogo).
    glm::vec2 camera(0.0f, 0.0f);
    glm::vec2 forward(0.0f, -1.0f);

    // Dois animais à frente: escolhe o mais próximo.
    std::vector<glm::vec2> ahead = {{0.0f, -2.5f}, {0.3f, -1.5f}};
    CHECK(chooseInteractionTarget(ahead, camera, forward, 3.0f, 30.0f) == 1);

    // Longe demais (4 > 3): nenhum.
    std::vector<glm::vec2> far = {{0.0f, -4.0f}};
    CHECK(chooseInteractionTarget(far, camera, forward, 3.0f, 30.0f) == -1);

    // Perto, mas fora da mira: 45 graus para o lado (limite é 30).
    std::vector<glm::vec2> side = {{1.5f, -1.5f}};
    CHECK(chooseInteractionTarget(side, camera, forward, 3.0f, 30.0f) == -1);

    // 25 graus para o lado ainda conta.
    float angle = 25.0f * 3.14159265f / 180.0f;
    std::vector<glm::vec2> almost = {{2.0f * std::sin(angle), -2.0f * std::cos(angle)}};
    CHECK(chooseInteractionTarget(almost, camera, forward, 3.0f, 30.0f) == 0);

    // Atrás da câmera: nenhum, mesmo bem perto.
    std::vector<glm::vec2> behind = {{0.0f, 1.0f}};
    CHECK(chooseInteractionTarget(behind, camera, forward, 3.0f, 30.0f) == -1);
}

void testTurning() {
    // O modelo olha para +Z sem giro; para olhar para +X precisa de 90 graus.
    CHECK(near(yawTowards(glm::vec2(0.0f), glm::vec2(0.0f, 5.0f)), 0.0f));
    CHECK(near(yawTowards(glm::vec2(0.0f), glm::vec2(5.0f, 0.0f)), 90.0f));
    CHECK(near(std::fabs(yawTowards(glm::vec2(0.0f), glm::vec2(0.0f, -5.0f))), 180.0f));

    // Vira no máximo o passo pedido, pelo lado mais curto.
    CHECK(near(turnTowards(0.0f, 90.0f, 10.0f), 10.0f));
    CHECK(near(turnTowards(10.0f, 350.0f, 5.0f), 5.0f));   // de 10 para 350: gira para trás
    CHECK(near(turnTowards(80.0f, 90.0f, 30.0f), 90.0f));  // perto: chega direto
}

void testWanderPickInCircle() {
    std::mt19937 rng(42u);
    const glm::vec2 home(5.0f, -3.0f);
    const float radius = 3.0f;

    int innerCount = 0;
    int outerCount = 0;
    for (int i = 0; i < 1000; i++) {
        glm::vec2 point = pickRandomPointInCircle(home, radius, rng);
        float dist = glm::length(point - home);
        CHECK(dist <= radius + 1e-4f);
        if (dist < radius * 0.5f) {
            innerCount++;
        } else {
            outerCount++;
        }
    }
    // Em um disco uniforme, 1/4 dos pontos cai no raio interno e 3/4 na coroa externa.
    CHECK(innerCount > 150);
    CHECK(outerCount > 600);
}

void testWanderIdleToWalkTransition() {
    std::mt19937 rng(123u);
    const WanderConfig config{3.0f, 1.0f, 360.0f, 2.0f, 5.0f, 0.15f};
    AnimalState state = AnimalState::Idle;
    glm::vec2 pos(1.0f, 2.0f);
    float rotationY = 0.0f;
    WanderState wander{pos, pos, 1.0f};

    stepWander(state, pos, rotationY, wander, config, 0.5f, rng);
    CHECK(state == AnimalState::Idle);
    CHECK(near(pos.x, 1.0f) && near(pos.y, 2.0f));

    stepWander(state, pos, rotationY, wander, config, 0.6f, rng);
    CHECK(state == AnimalState::Walk);
    CHECK(glm::length(wander.target - wander.home) <= config.radius + 1e-4f);
}

void testWanderArrivalAndStayInBounds() {
    std::mt19937 rng(777u);
    const WanderConfig config{3.0f, 1.0f, 360.0f, 2.0f, 5.0f, 0.15f};
    const glm::vec2 home(-4.0f, 6.0f);
    AnimalState state = AnimalState::Idle;
    glm::vec2 pos = home;
    float rotationY = 0.0f;
    WanderState wander{home, home, 0.5f};

    int idleToWalk = 0;
    int walkToIdle = 0;
    bool rotatedTowardTarget = false;

    for (int i = 0; i < 5000; i++) {
        AnimalState before = state;
        float yawBefore = rotationY;
        stepWander(state, pos, rotationY, wander, config, 0.05f, rng);

        if (before == AnimalState::Idle && state == AnimalState::Walk) {
            idleToWalk++;
        }
        if (before == AnimalState::Walk && state == AnimalState::Idle) {
            walkToIdle++;
        }
        if (before == AnimalState::Walk && std::fabs(rotationY - yawBefore) > 1e-3f) {
            rotatedTowardTarget = true;
        }
        CHECK(glm::length(pos - home) <= config.radius + 1e-3f);
    }

    CHECK(idleToWalk >= 10);
    CHECK(walkToIdle >= 10);
    CHECK(rotatedTowardTarget);
}

void testWanderReactionPriority() {
    std::mt19937 rng(99u);
    const WanderConfig config{3.0f, 1.0f, 360.0f, 2.0f, 5.0f, 0.15f};
    AnimalState state = AnimalState::Reacting;
    glm::vec2 pos(2.0f, -1.0f);
    float rotationY = 45.0f;
    WanderState wander{glm::vec2(0.0f), glm::vec2(3.0f, 0.0f), 0.0f};

    stepWander(state, pos, rotationY, wander, config, 0.1f, rng);
    CHECK(state == AnimalState::Reacting);
    CHECK(near(pos.x, 2.0f) && near(pos.y, -1.0f));
    CHECK(near(rotationY, 45.0f));
}

}  // namespace

int main() {
    testPushOut();
    testFenceHasNoGaps();
    testWideBuilding();
    testTerrainLimits();
    testInteractionTarget();
    testTurning();
    testWanderPickInCircle();
    testWanderIdleToWalkTransition();
    testWanderArrivalAndStayInBounds();
    testWanderReactionPriority();

    if (failures > 0) {
        std::printf("%d verificações falharam.\n", failures);
        return 1;
    }
    std::printf("Todos os testes passaram.\n");
    return 0;
}
