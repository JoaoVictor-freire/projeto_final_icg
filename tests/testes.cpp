// Testes da lógica que não depende de janela nem de OpenGL (inclui a animação
// esquelética, que lê os FBX dos animais com o Assimp).
// Rodar: cmake --build build && ctest --test-dir build --output-on-failure

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include <string>

#include "anim/Animation.h"
#include "anim/Animator.h"
#include "anim/Bone.h"
#include "core/Paths.h"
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

// ---------------------------------------------------------------------------
// Animação esquelética (etapa 9)
// ---------------------------------------------------------------------------

bool isFinite(const glm::mat4& m) {
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            if (!std::isfinite(m[c][r])) {
                return false;
            }
        }
    }
    return true;
}

bool isIdentity(const glm::mat4& m) {
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            if (!near(m[c][r], c == r ? 1.0f : 0.0f, 1e-6f)) {
                return false;
            }
        }
    }
    return true;
}

void testBoneInterpolation() {
    // De t = 0 a t = 10: anda 10 em X, gira 90 graus em Y e a escala vai de 1 a 3.
    glm::quat quarterTurn = glm::angleAxis(glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    Bone bone("osso", {{glm::vec3(0.0f), 0.0f}, {glm::vec3(10.0f, 0.0f, 0.0f), 10.0f}},
              {{glm::quat(1.0f, 0.0f, 0.0f, 0.0f), 0.0f}, {quarterTurn, 10.0f}},
              {{glm::vec3(1.0f), 0.0f}, {glm::vec3(3.0f), 10.0f}});

    // No meio: posição 5, giro de 45 graus (slerp) e escala 2.
    // O ponto (1, 0, 0) vira (2, 0, 0), depois gira 45 graus e anda 5 em X.
    glm::vec4 p = bone.update(5.0f) * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    float half = 2.0f * std::sqrt(0.5f);
    CHECK(near(p.x, 5.0f + half) && near(p.y, 0.0f) && near(p.z, -half));

    // Origem do osso: só a translação.
    glm::vec4 origin = bone.update(2.5f) * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    CHECK(near(origin.x, 2.5f) && near(origin.y, 0.0f) && near(origin.z, 0.0f));

    // Antes do primeiro quadro vale o primeiro; depois do último, o último.
    CHECK(isIdentity(bone.update(-1.0f)));
    glm::vec4 end = bone.update(99.0f) * glm::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    CHECK(near(end.x, 10.0f) && near(end.y, 0.0f) && near(end.z, -3.0f));

    // Osso sem quadros-chave: identidade, sem travar.
    Bone empty("vazio", {}, {}, {});
    CHECK(isIdentity(empty.update(1.0f)));
}

void testAnimatorWithoutData() {
    // Sem esqueleto e sem clipe: todas as matrizes ficam identidade.
    Animator animator;
    animator.playClip(nullptr);
    animator.update(0.016f);
    CHECK(animator.finalBoneMatrices().size() == static_cast<size_t>(kMaxBones));
    bool allIdentity = true;
    for (const glm::mat4& m : animator.finalBoneMatrices()) {
        allIdentity = allIdentity && isIdentity(m);
    }
    CHECK(allIdentity);
    CHECK(!animator.finished());
}

// Caixa dos vértices de uma cena carregada com PreTransformVertices (como o Model).
void staticBounds(const aiScene* scene, glm::vec3& min, glm::vec3& max) {
    min = glm::vec3(std::numeric_limits<float>::max());
    max = glm::vec3(std::numeric_limits<float>::lowest());
    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        const aiMesh* mesh = scene->mMeshes[m];
        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            glm::vec3 v(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
            min = glm::min(min, v);
            max = glm::max(max, v);
        }
    }
}

// Caixa dos vértices depois do skinning na CPU, com as mesmas contas do skinned.vert.
void skinnedBounds(const aiScene* scene, const AnimationData& data, const Animator& animator,
                   glm::vec3& min, glm::vec3& max) {
    min = glm::vec3(std::numeric_limits<float>::max());
    max = glm::vec3(std::numeric_limits<float>::lowest());
    const std::vector<glm::mat4>& bones = animator.finalBoneMatrices();
    for (unsigned int m = 0; m < scene->mNumMeshes; m++) {
        const aiMesh* mesh = scene->mMeshes[m];
        std::vector<VertexBones> vertexBones = readVertexBones(mesh, data.bones);
        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            glm::mat4 skin(0.0f);
            for (int k = 0; k < 4; k++) {
                if (vertexBones[i].ids[k] >= 0) {
                    skin += bones[vertexBones[i].ids[k]] * vertexBones[i].weights[k];
                }
            }
            glm::vec4 v = skin * glm::vec4(mesh->mVertices[i].x, mesh->mVertices[i].y,
                                           mesh->mVertices[i].z, 1.0f);
            min = glm::min(min, glm::vec3(v));
            max = glm::max(max, glm::vec3(v));
        }
    }
}

bool boxesMatch(const glm::vec3& minA, const glm::vec3& maxA, const glm::vec3& minB,
                const glm::vec3& maxB, float relativeTolerance) {
    float size = glm::length(maxB - minB);
    return glm::length(minA - minB) < relativeTolerance * size &&
           glm::length(maxA - maxB) < relativeTolerance * size;
}

void testRealAnimals() {
    struct AnimalFile {
        const char* file;
        float sceneScale;  // escala usada no assets/scene.txt
        bool hasWalk;
    };
    const AnimalFile animals[] = {
        {"Cow.fbx", 0.0031f, true},     {"Horse.fbx", 0.00275f, true},
        {"Pig.fbx", 0.002f, false},     {"Sheep.fbx", 0.0023f, false},
        {"Llama.fbx", 0.0031f, false},
    };

    for (const AnimalFile& animal : animals) {
        std::string path = projectPath(std::string("assets/models/animals/") + animal.file);

        // Mesmas opções do SkinnedModel e do Model, para comparar os dois.
        Assimp::Importer skinnedImporter;
        const aiScene* skinnedScene = skinnedImporter.ReadFile(
            path, aiProcess_Triangulate | aiProcess_GenNormals | aiProcess_JoinIdenticalVertices |
                      aiProcess_LimitBoneWeights);
        Assimp::Importer staticImporter;
        const aiScene* staticScene = staticImporter.ReadFile(
            path, aiProcess_Triangulate | aiProcess_GenNormals | aiProcess_JoinIdenticalVertices |
                      aiProcess_PreTransformVertices);
        CHECK(skinnedScene != nullptr && staticScene != nullptr);
        if (!skinnedScene || !staticScene) {
            std::printf("  %s não abriu\n", animal.file);
            continue;
        }

        AnimationData data = loadAnimationData(skinnedScene);
        CHECK(!data.bones.empty() && data.bones.size() <= static_cast<size_t>(kMaxBones));
        CHECK(data.boneOffsets.size() == data.bones.size());
        CHECK(data.findClip("Idle") != nullptr);
        CHECK(data.findClip("Jump") != nullptr);
        CHECK((data.findClip("Walk") != nullptr) == animal.hasWalk);
        CHECK(data.findClip("Armature|Idle") == data.findClip("Idle"));
        CHECK(data.findClip("Dance") == nullptr);
        if (animal.hasWalk) {
            // "Walk" não pode pegar o "WalkSlow".
            CHECK(data.findClip("Walk") != data.findClip("WalkSlow"));
        }

        // Caixa da pose de repouso: igual à do Model (PreTransformVertices),
        // tanto pela transformação das malhas quanto pelo skinning com os ossos.
        glm::vec3 staticMin, staticMax;
        staticBounds(staticScene, staticMin, staticMax);

        std::vector<glm::mat4> meshTransforms = meshBindTransforms(skinnedScene);
        glm::vec3 bindMin(std::numeric_limits<float>::max());
        glm::vec3 bindMax(std::numeric_limits<float>::lowest());
        for (unsigned int m = 0; m < skinnedScene->mNumMeshes; m++) {
            const aiMesh* mesh = skinnedScene->mMeshes[m];
            for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
                glm::vec3 v(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);
                v = glm::vec3(meshTransforms[m] * glm::vec4(v, 1.0f));
                bindMin = glm::min(bindMin, v);
                bindMax = glm::max(bindMax, v);
            }
        }
        CHECK(boxesMatch(bindMin, bindMax, staticMin, staticMax, 1e-4f));

        Animator animator(&data);
        animator.playClip(nullptr);  // pose de repouso
        animator.update(0.0f);
        glm::vec3 skinMin, skinMax;
        skinnedBounds(skinnedScene, data, animator, skinMin, skinMax);
        CHECK(boxesMatch(skinMin, skinMax, staticMin, staticMax, 0.02f));

        // Na escala do scene.txt: entre 0,5 e 2,5 m de altura, com os pés no chão.
        float height = (staticMax.y - staticMin.y) * animal.sceneScale;
        CHECK(height > 0.5f && height < 2.5f);
        CHECK(std::fabs(skinMin.y * animal.sceneScale) < 0.05f);

        std::printf("  %-10s %2zu ossos, altura %.2f m, caixa estática (%.0f %.0f %.0f)-(%.0f %.0f %.0f), "
                    "skinning (%.0f %.0f %.0f)-(%.0f %.0f %.0f)\n",
                    animal.file, data.bones.size(), height, staticMin.x, staticMin.y, staticMin.z,
                    staticMax.x, staticMax.y, staticMax.z, skinMin.x, skinMin.y, skinMin.z, skinMax.x,
                    skinMax.y, skinMax.z);

        // Todos os clipes, passando pelo fim (repetição): nenhuma matriz com NaN/Inf.
        bool allFinite = true;
        for (const AnimationClip& clip : data.clips) {
            animator.playClip(&clip, true);
            float seconds = clip.duration() / clip.ticksPerSecond();
            for (int step = 0; step < 100; step++) {
                animator.update(seconds * 0.03f);
                for (const glm::mat4& m : animator.finalBoneMatrices()) {
                    allFinite = allFinite && isFinite(m);
                }
            }
        }
        CHECK(allFinite);

        // Jump sem repetição termina depois da duração do clipe, e não antes.
        const AnimationClip* jump = data.findClip("Jump");
        if (jump) {
            float seconds = jump->duration() / jump->ticksPerSecond();
            animator.playClip(jump, false);
            animator.update(seconds * 0.9f);
            CHECK(!animator.finished());
            animator.update(seconds * 0.2f);
            CHECK(animator.finished());
        }
    }
}

void testAnimatorSpeed() {
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(projectPath("assets/models/animals/Cow.fbx"),
                                             aiProcess_Triangulate | aiProcess_LimitBoneWeights);
    CHECK(scene != nullptr);
    if (!scene) {
        return;
    }
    AnimationData data = loadAnimationData(scene);
    Animator animator(&data);
    animator.playClip(data.findClip("Walk"));

    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 1000; i++) {
        animator.update(1.0f / 60.0f);
    }
    auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start);
    std::printf("  1000 Animator::update da vaca: %.2f ms\n", elapsed.count());
    CHECK(elapsed.count() < 100.0);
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
    testBoneInterpolation();
    testAnimatorWithoutData();
    testRealAnimals();
    testAnimatorSpeed();

    if (failures > 0) {
        std::printf("%d verificações falharam.\n", failures);
        return 1;
    }
    std::printf("Todos os testes passaram.\n");
    return 0;
}
