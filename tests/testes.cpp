// Testes da lógica que não depende de janela nem de OpenGL (inclui a animação
// esquelética, que lê os FBX dos animais com o Assimp).
// Rodar: cmake --build build && ctest --test-dir build --output-on-failure

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/matrix.hpp>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <map>
#include <random>
#include <sstream>
#include <string>

#include "anim/Animation.h"
#include "anim/Animator.h"
#include "anim/Bone.h"
#include "Config.h"
#include "core/Paths.h"
#include "scene/BuildingCollision.h"
#include "scene/Collision.h"
#include "scene/DayCycle.h"
#include "scene/Interaction.h"
#include "scene/Spline.h"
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

void testCatmullRomSpline() {
    std::vector<glm::vec3> points = {
        glm::vec3(0.0f, 5.0f, 10.0f),
        glm::vec3(10.0f, 6.0f, 0.0f),
        glm::vec3(0.0f, 7.0f, -10.0f),
        glm::vec3(-10.0f, 6.0f, 0.0f),
        glm::vec3(-5.0f, 5.5f, 8.0f),
    };
    CatmullRomSpline spline(points, true);

    // Passa exatamente por todos os pontos de controle em t = i / N.
    for (std::size_t i = 0; i < points.size(); ++i) {
        float t = static_cast<float>(i) / static_cast<float>(points.size());
        glm::vec3 p = spline.evaluate(t);
        CHECK(glm::length(p - points[i]) < 1e-4f);
    }

    // Wrap suave em t = 0, t = 1 e valores fora de [0, 1).
    CHECK(glm::length(spline.evaluate(0.0f) - spline.evaluate(1.0f)) < 1e-4f);
    CHECK(glm::length(spline.evaluate(-0.25f) - spline.evaluate(0.75f)) < 1e-4f);
    CHECK(glm::length(spline.evaluate(1.3f) - spline.evaluate(0.3f)) < 1e-4f);
    CHECK(glm::length(spline.evaluate(0.9999f) - spline.evaluate(0.0f)) < 0.05f);

    // Continuidade e tangente analítica finita, unitária e não nula ao longo do laço.
    const int samples = 100;
    glm::vec3 prev = spline.evaluate(0.0f);
    for (int i = 1; i <= samples; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(samples);
        glm::vec3 curr = spline.evaluate(t);
        glm::vec3 tan = spline.tangent(t);
        CHECK(std::isfinite(curr.x) && std::isfinite(curr.y) && std::isfinite(curr.z));
        CHECK(std::isfinite(tan.x) && std::isfinite(tan.y) && std::isfinite(tan.z));
        CHECK(near(glm::length(tan), 1.0f, 1e-3f));
        CHECK(glm::length(curr - prev) < 1.5f);
        prev = curr;
    }

    // Seguro com menos de 4 pontos.
    CatmullRomSpline emptySpline({});
    CHECK(glm::length(emptySpline.evaluate(0.5f)) < 1e-5f);
    CHECK(glm::length(emptySpline.tangent(0.5f) - glm::vec3(0.0f, 0.0f, -1.0f)) < 1e-5f);

    CatmullRomSpline tinySpline({glm::vec3(1.0f, 2.0f, 3.0f), glm::vec3(4.0f, 5.0f, 6.0f)});
    CHECK(glm::length(tinySpline.evaluate(0.5f) - glm::vec3(1.0f, 2.0f, 3.0f)) < 1e-5f);
    CHECK(glm::length(tinySpline.tangent(0.5f) - glm::vec3(0.0f, 0.0f, -1.0f)) < 1e-5f);
}

void testAnimatorCrossfade() {
    // Primeiro, prova direta em LocalPose: misturar 0° e 150° via TRS + SLERP
    // mantém determinante unitário (1.0), sem o encolhimento do lerp de matrizes.
    LocalPose poseA{glm::vec3(0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f)};
    LocalPose poseB{glm::vec3(2.0f, 0.0f, 0.0f),
                    glm::angleAxis(glm::radians(150.0f), glm::vec3(0.0f, 1.0f, 0.0f)),
                    glm::vec3(1.0f)};
    glm::mat4 slerpMid = composeTransform(blendPose(poseA, poseB, 0.5f));
    CHECK(isFinite(slerpMid));
    CHECK(near(glm::determinant(glm::mat3(slerpMid)), 1.0f, 1e-4f));

    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(projectPath("assets/models/animals/Cow.fbx"),
                                             aiProcess_Triangulate | aiProcess_LimitBoneWeights);
    CHECK(scene != nullptr);
    if (!scene) {
        return;
    }
    AnimationData data = loadAnimationData(scene);
    const AnimationClip* idle = data.findClip("Idle");
    const AnimationClip* walk = data.findClip("Walk");
    CHECK(idle != nullptr && walk != nullptr);
    if (!idle || !walk) {
        return;
    }

    const int boneCount = std::min<int>(kMaxBones, static_cast<int>(data.boneOffsets.size()));

    // Escala de referência na pose de repouso (determinante da parte 3x3).
    Animator bindRef(&data);
    bindRef.playClip(nullptr);
    bindRef.update(0.0f);
    std::vector<float> bindDet(boneCount);
    for (int i = 0; i < boneCount; ++i) {
        bindDet[i] = glm::determinant(glm::mat3(bindRef.finalBoneMatrices()[i]));
    }

    // Começa em Idle (primeiro playClip: snap imediato, sem misturar com identidade).
    Animator animator(&data);
    animator.playClip(idle, true);
    animator.update(0.25f);
    const std::vector<glm::mat4> idlePose = animator.finalBoneMatrices();

    // Referência pura de Walk (sem crossfade) em t = 0.1s e t = 0.25s.
    Animator walkRef(&data);
    walkRef.playClip(walk, true, 0.0f);
    walkRef.update(0.1f);
    const std::vector<glm::mat4> walkMid = walkRef.finalBoneMatrices();
    walkRef.update(0.15f);
    const std::vector<glm::mat4> walkEnd = walkRef.finalBoneMatrices();

    // Troca de Idle para Walk com blendDuration = 0.2s.
    animator.playClip(walk, true, 0.2f);
    animator.update(0.1f);  // alpha = 0.5

    bool allFiniteMid = true;
    bool preservesScale = true;
    bool differsFromIdle = false;
    bool differsFromWalk = false;
    for (int i = 0; i < boneCount; ++i) {
        const glm::mat4& m = animator.finalBoneMatrices()[i];
        allFiniteMid = allFiniteMid && isFinite(m);
        float det = glm::determinant(glm::mat3(m));
        if (!(det > 0.0f && near(det, bindDet[i], 1e-3f * bindDet[i]))) {
            preservesScale = false;
        }
        for (int c = 0; c < 4; ++c) {
            for (int r = 0; r < 4; ++r) {
                if (std::fabs(m[c][r] - idlePose[i][c][r]) > 1e-3f) {
                    differsFromIdle = true;
                }
                if (std::fabs(m[c][r] - walkMid[i][c][r]) > 1e-3f) {
                    differsFromWalk = true;
                }
            }
        }
    }
    CHECK(allFiniteMid);
    CHECK(preservesScale);
    CHECK(differsFromIdle);
    CHECK(differsFromWalk);

    // Em t = 0.25s (> 0.2s), o crossfade terminou e converge para Walk puro.
    animator.update(0.15f);
    bool allFiniteEnd = true;
    bool matchesEnd = true;
    for (int i = 0; i < boneCount; ++i) {
        const glm::mat4& m = animator.finalBoneMatrices()[i];
        allFiniteEnd = allFiniteEnd && isFinite(m);
        for (int c = 0; c < 4; ++c) {
            for (int r = 0; r < 4; ++r) {
                if (!near(m[c][r], walkEnd[i][c][r], 1e-4f)) {
                    matchesEnd = false;
                }
            }
        }
    }
    CHECK(allFiniteEnd);
    CHECK(matchesEnd);
}

void testSeparatePositions() {
    // Dois animais sobrepostos são afastados para >= r1 + r2 dentro do cercado.
    std::vector<glm::vec2> pos = {glm::vec2(0.0f, 0.0f), glm::vec2(0.5f, 0.0f)};
    std::vector<float> radii = {0.8f, 0.7f};
    std::vector<glm::vec2> homes = {glm::vec2(0.0f, 0.0f), glm::vec2(0.0f, 0.0f)};
    const float maxRadius = 3.0f;

    separatePositions(pos, radii, homes, maxRadius);
    CHECK(glm::length(pos[1] - pos[0]) >= radii[0] + radii[1] - 1e-4f);
    CHECK(glm::length(pos[0] - homes[0]) <= maxRadius + 1e-4f);
    CHECK(glm::length(pos[1] - homes[1]) <= maxRadius + 1e-4f);

    // Posições coincidentes: empurra ao longo de (1, 0).
    std::vector<glm::vec2> samePos = {glm::vec2(1.0f, 2.0f), glm::vec2(1.0f, 2.0f)};
    std::vector<float> sameRadii = {0.5f, 0.5f};
    std::vector<glm::vec2> sameHomes = {glm::vec2(1.0f, 2.0f), glm::vec2(1.0f, 2.0f)};
    separatePositions(samePos, sameRadii, sameHomes, 3.0f);
    CHECK(near(samePos[0].x, 0.5f) && near(samePos[0].y, 2.0f));
    CHECK(near(samePos[1].x, 1.5f) && near(samePos[1].y, 2.0f));

    // Animal perto da borda do raio máximo nunca sai de home + maxRadius.
    std::vector<glm::vec2> edgePos = {glm::vec2(2.8f, 0.0f), glm::vec2(2.6f, 0.0f)};
    std::vector<float> edgeRadii = {0.8f, 0.8f};
    std::vector<glm::vec2> edgeHomes = {glm::vec2(0.0f, 0.0f), glm::vec2(0.0f, 0.0f)};
    separatePositions(edgePos, edgeRadii, edgeHomes, maxRadius);
    CHECK(glm::length(edgePos[0] - edgeHomes[0]) <= maxRadius + 1e-4f);
    CHECK(glm::length(edgePos[1] - edgeHomes[1]) <= maxRadius + 1e-4f);

    // Animais já separados não mudam de lugar.
    std::vector<glm::vec2> farPos = {glm::vec2(-2.0f, 0.0f), glm::vec2(2.0f, 0.0f)};
    separatePositions(farPos, radii, homes, maxRadius);
    CHECK(near(farPos[0].x, -2.0f) && near(farPos[1].x, 2.0f));
}

bool nearVec(const glm::vec3& a, const glm::vec3& b, float tolerance = 1e-3f) {
    return near(a.x, b.x, tolerance) && near(a.y, b.y, tolerance) && near(a.z, b.z, tolerance);
}

void testDayCycle() {
    // A elevação inicial reproduz exatamente o sol da tarde de config::kSunDirection,
    // e a iluminação dela é a mesma de antes do ciclo do dia.
    float start = initialSunElevation();
    SunLighting day = computeSunLighting(start);
    CHECK(nearVec(day.direction, glm::normalize(config::kSunDirection)));
    CHECK(nearVec(day.sunColor, config::kSunColor));
    CHECK(nearVec(day.skyAmbient, config::kSkyAmbient));
    CHECK(nearVec(day.groundAmbient, config::kGroundAmbient));
    CHECK(nearVec(day.skyTint, glm::vec3(1.0f)));
    CHECK(near(day.shadowStrength, 1.0f));

    // A direção é sempre unitária e só a altura muda (mesmo azimute).
    for (float e = config::kSunMinElevation; e <= config::kSunMaxElevation; e += 0.1f) {
        glm::vec3 d = sunDirectionForElevation(e);
        CHECK(near(glm::length(d), 1.0f));
        CHECK(near(d.y, std::sin(e)));
        CHECK(d.x * config::kSunDirection.x + d.z * config::kSunDirection.z > 0.0f);
    }

    // Pôr do sol: luz mais alaranjada (menos azul relativo) e céu mais escuro.
    SunLighting sunset = computeSunLighting(0.12f);
    CHECK(sunset.sunColor.b / sunset.sunColor.r < day.sunColor.b / day.sunColor.r);
    CHECK(sunset.skyTint.b < 1.0f && sunset.shadowStrength > 0.0f);

    // Noite: sem sol direto, sem sombra, céu azul-escuro.
    SunLighting night = computeSunLighting(config::kSunMinElevation);
    CHECK(nearVec(night.sunColor, glm::vec3(0.0f)));
    CHECK(near(night.shadowStrength, 0.0f));
    CHECK(nearVec(night.skyTint, config::kNightSkyTint));
    CHECK(near(computeSunLighting(0.0f).shadowStrength, 0.0f));  // horizonte: sombra já sumiu

    // Mudança suave: um passo pequeno de elevação nunca dá salto de cor.
    for (float e = config::kSunMinElevation; e < config::kSunMaxElevation; e += 0.01f) {
        SunLighting a = computeSunLighting(e);
        SunLighting b = computeSunLighting(e + 0.01f);
        CHECK(glm::length(a.sunColor - b.sunColor) < 0.1f);
        CHECK(glm::length(a.skyTint - b.skyTint) < 0.1f);
        CHECK(std::fabs(a.shadowStrength - b.shadowStrength) < 0.1f);
    }
}

glm::vec2 rotateAndTranslateXZ(const glm::vec2& localScaled, const glm::vec2& pos, float rotYDeg) {
    float a = glm::radians(rotYDeg);
    float c = std::cos(a);
    float s = std::sin(a);
    return glm::vec2(pos.x + c * localScaled.x + s * localScaled.y,
                     pos.y - s * localScaled.x + c * localScaled.y);
}

std::vector<Circle> buildWorldWallCircles(const std::string& modelPath, const glm::vec2& pos,
                                          float rotYDeg, float scale) {
    std::vector<Circle> out;
    for (const LocalBoxXZ& box : openBuildingCollisionBoxes(modelPath)) {
        for (const Circle& c :
             circlesForRectangle(box.min * scale, box.max * scale, config::kWallCollisionRadius)) {
            out.push_back({rotateAndTranslateXZ(c.center, pos, rotYDeg), c.radius});
        }
    }
    return out;
}

void testOpenBuildingsAndDoors() {
    // 1. House_1_Open em (-6, -26), rotY = 0, escala = 3:
    //    Com porta aberta, a câmera entra pela porta frontal (+Z -> -Z) até o centro (-6, -26),
    //    mas não atravessa a parede do fundo nem um animal consegue passar pelo vão.
    std::vector<Circle> houseWalls =
        buildWorldWallCircles("models/village/House_1_Open.obj", glm::vec2(-6.0f, -26.0f), 0.0f, 3.0f);
    CHECK(!houseWalls.empty());

    glm::vec2 cam(-6.0f, -22.0f);
    for (int step = 0; step < 45; step++) {
        cam.y -= 0.1f;
        cam = pushOutOfCircles(cam, config::kCameraRadius, houseWalls);
    }
    CHECK(cam.y < -25.5f);  // entrou no meio da casa

    // Continua andando para o fundo (-Z): para na parede traseira interna (z ≈ -27.995 + 0.30).
    for (int step = 0; step < 50; step++) {
        cam.y -= 0.1f;
        cam = pushOutOfCircles(cam, config::kCameraRadius, houseWalls);
    }
    CHECK(cam.y > -27.8f);

    // Com a porta fechada, os círculos da folha bloqueiam a entrada.
    std::vector<Circle> houseClosed = houseWalls;
    for (const Circle& c : circlesForRectangle(glm::vec2(-0.02f, -0.02f), glm::vec2(0.92f, 0.09f),
                                               config::kWallCollisionRadius)) {
        houseClosed.push_back({rotateAndTranslateXZ(c.center, glm::vec2(-6.45f, -23.5205f), 0.0f),
                               c.radius});
    }
    glm::vec2 blockedCam(-6.0f, -22.0f);
    for (int step = 0; step < 40; step++) {
        blockedCam.y -= 0.1f;
        blockedCam = pushOutOfCircles(blockedCam, config::kCameraRadius, houseClosed);
    }
    CHECK(blockedCam.y > -23.4f);

    // Animal (raio 0.85) não passa pelo vão da porta mesmo com ela aberta.
    glm::vec2 animalPos(-6.0f, -22.0f);
    for (int step = 0; step < 40; step++) {
        animalPos.y -= 0.1f;
        animalPos = pushOutOfCircles(animalPos, config::kAnimalSeparationRadius, houseWalls);
    }
    CHECK(animalPos.y > -23.5f);

    // 2. Stable_Open em (10, -28), rotY = 0, escala = 3: entra pela porta lateral (-X -> +X).
    std::vector<Circle> stableWalls =
        buildWorldWallCircles("models/village/Stable_Open.obj", glm::vec2(10.0f, -28.0f), 0.0f, 3.0f);
    glm::vec2 camStable(-1.8f, -28.51f);
    for (int step = 0; step < 45; step++) {
        camStable.x += 0.1f;
        camStable = pushOutOfCircles(camStable, config::kCameraRadius, stableWalls);
    }
    CHECK(camStable.x > 1.5f);  // entrou na ala esquerda do celeiro

    // 3. Mill_Open em (30, -36), rotY = -30°, escala = 3: entra na direção rotacionada da porta.
    std::vector<Circle> millWalls =
        buildWorldWallCircles("models/village/Mill_Open.obj", glm::vec2(30.0f, -36.0f), -30.0f, 3.0f);
    glm::vec2 millInward = glm::normalize(rotateAndTranslateXZ(glm::vec2(0.017f, 0.0f),
                                                               glm::vec2(30.0f, -36.0f), -30.0f) -
                                          rotateAndTranslateXZ(glm::vec2(0.017f, 3.8f),
                                                               glm::vec2(30.0f, -36.0f), -30.0f));
    glm::vec2 camMill =
        rotateAndTranslateXZ(glm::vec2(0.017f, 3.8f), glm::vec2(30.0f, -36.0f), -30.0f);
    for (int step = 0; step < 40; step++) {
        camMill += millInward * 0.1f;
        camMill = pushOutOfCircles(camMill, config::kCameraRadius, millWalls);
    }
    CHECK(glm::length(camMill - glm::vec2(30.0f, -36.0f)) < 1.0f);  // chegou ao centro do moinho
}

void testInteriorPropsSceneAndDoorSound() {
    // 1. Som da porta existe e tem cabeçalho RIFF/WAVE válido.
    std::ifstream wavFile(projectPath(config::kDoorSound), std::ios::binary);
    CHECK(wavFile.good());
    char header[12] = {};
    wavFile.read(header, sizeof(header));
    CHECK(wavFile.gcount() == 12);
    CHECK(std::string(header, 4) == "RIFF" && std::string(header + 8, 4) == "WAVE");

    // 2. Carrega todos os objetos estáticos do assets/scene.txt com o Assimp (sem OpenGL),
    //    confere os modelos de interior, a contagem de lampiões e a caminhada livre
    //    da porta até o centro da Casa, do Celeiro e do Moinho com toda a mobília presente.
    std::ifstream sceneFile(projectPath(config::kSceneFile));
    CHECK(sceneFile.good());

    struct Bounds {
        glm::vec3 min;
        glm::vec3 max;
    };
    std::map<std::string, Bounds> boundsCache;
    std::vector<Circle> allStaticObstacles;
    int lanternLights = 0;

    std::string line;
    while (std::getline(sceneFile, line)) {
        line = line.substr(0, line.find('#'));
        std::istringstream fields(line);
        std::string type, modelRel;
        float x = 0.0f, y = 0.0f, z = 0.0f, rotY = 0.0f, scale = 1.0f;
        if (!(fields >> type >> modelRel >> x >> y >> z >> rotY >> scale)) {
            continue;
        }
        if (type != "objeto") {
            continue;
        }

        auto it = boundsCache.find(modelRel);
        if (it == boundsCache.end()) {
            Assimp::Importer importer;
            std::string fullPath = projectPath(std::string(config::kAssetsDir) + "/" + modelRel);
            const aiScene* ai = importer.ReadFile(
                fullPath, aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
                              aiProcess_PreTransformVertices);
            CHECK(ai != nullptr && ai->mNumMeshes > 0);
            if (!ai || ai->mNumMeshes == 0) {
                continue;
            }
            Bounds b;
            staticBounds(ai, b.min, b.max);
            it = boundsCache.emplace(modelRel, b).first;
        }

        if (pathEndsWith(modelRel, "Lantern.obj") && lanternLights < config::kMaxPointLights) {
            lanternLights++;
        }

        std::vector<LocalBoxXZ> wallBoxes = openBuildingCollisionBoxes(modelRel);
        if (!wallBoxes.empty()) {
            for (const LocalBoxXZ& box : wallBoxes) {
                for (const Circle& c : circlesForRectangle(box.min * scale, box.max * scale,
                                                           config::kWallCollisionRadius)) {
                    allStaticObstacles.push_back(
                        {rotateAndTranslateXZ(c.center, glm::vec2(x, z), rotY), c.radius});
                }
            }
        } else {
            glm::vec3 bMin = it->second.min * scale;
            glm::vec3 bMax = it->second.max * scale;
            if (bMax.y - bMin.y >= config::kStepOverHeight) {
                for (const Circle& c : circlesForRectangle(glm::vec2(bMin.x, bMin.z),
                                                           glm::vec2(bMax.x, bMax.z),
                                                           config::kMinCollisionRadius)) {
                    allStaticObstacles.push_back(
                        {rotateAndTranslateXZ(c.center, glm::vec2(x, z), rotY), c.radius});
                }
            }
        }
    }

    // 3 lampiões internos (Casa, Celeiro e Moinho) dentro de MAX_POINT_LIGHTS = 4.
    CHECK(lanternLights == 3);
    // Tapete e lampião não devem gerar colisão no chão (< kStepOverHeight).
    CHECK(boundsCache.count("models/interior/Rug.obj") == 1);
    CHECK(boundsCache["models/interior/Rug.obj"].max.y -
              boundsCache["models/interior/Rug.obj"].min.y <
          config::kStepOverHeight);
    CHECK(boundsCache["models/interior/Lantern.obj"].max.y -
              boundsCache["models/interior/Lantern.obj"].min.y <
          config::kStepOverHeight);

    // Corredor livre na Casa mobiliada: da entrada (-6, -22) até o centro (-6, -26).
    glm::vec2 camHouse(-6.0f, -22.0f);
    for (int step = 0; step < 42; step++) {
        camHouse.y -= 0.1f;
        camHouse = pushOutOfCircles(camHouse, config::kCameraRadius, allStaticObstacles);
    }
    CHECK(glm::length(camHouse - glm::vec2(-6.0f, -26.0f)) < 0.35f);

    // Corredor livre no Celeiro mobiliado: da porta (-1.5, -28.51) até o centro (3.95, -28.51).
    glm::vec2 camStable(-1.5f, -28.51f);
    for (int step = 0; step < 55; step++) {
        camStable.x += 0.1f;
        camStable = pushOutOfCircles(camStable, config::kCameraRadius, allStaticObstacles);
    }
    CHECK(camStable.x > 3.5f && std::fabs(camStable.y - (-28.51f)) < 0.25f);

    // Corredor livre no Moinho mobiliado: da entrada rotacionada até o centro (30, -36).
    glm::vec2 millEntry =
        rotateAndTranslateXZ(glm::vec2(0.017f, 3.6f), glm::vec2(30.0f, -36.0f), -30.0f);
    glm::vec2 millDir = glm::normalize(glm::vec2(30.0f, -36.0f) - millEntry);
    glm::vec2 camMill = millEntry;
    for (int step = 0; step < 36; step++) {
        camMill += millDir * 0.1f;
        camMill = pushOutOfCircles(camMill, config::kCameraRadius, allStaticObstacles);
    }
    CHECK(glm::length(camMill - glm::vec2(30.0f, -36.0f)) < 0.45f);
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
    testCatmullRomSpline();
    testAnimatorCrossfade();
    testSeparatePositions();
    testDayCycle();
    testOpenBuildingsAndDoors();
    testInteriorPropsSceneAndDoorSound();

    if (failures > 0) {
        std::printf("%d verificações falharam.\n", failures);
        return 1;
    }
    std::printf("Todos os testes passaram.\n");
    return 0;
}
