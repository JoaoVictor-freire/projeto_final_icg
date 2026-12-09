#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <memory>
#include <string>
#include <vector>

#include "anim/Animation.h"
#include "render/SkinnedMesh.h"

class Texture;

// Modelo com esqueleto e animações (os FBX dos animais). Diferente de Model,
// é lido sem aiProcess_PreTransformVertices: os vértices ficam no espaço da
// malha e quem os leva para a pose certa são as matrizes dos ossos (skinning na CPU).
class SkinnedModel {
public:
    // Carrega o arquivo. Se falhar (ou se ele não tiver ossos), isLoaded()
    // fica false e quem chamou deve usar um Model estático no lugar.
    explicit SkinnedModel(const std::string& path);

    // Desenha todas as partes deformadas pelas matrizes dos ossos na matriz GL_MODELVIEW atual.
    void draw(const std::vector<glm::mat4>& boneMatrices) const;

    // Só os triângulos deformados, sem material nem textura: usado na projeção de sombras.
    void drawGeometry(const std::vector<glm::mat4>& boneMatrices) const;

    bool isLoaded() const { return loaded_; }

    // Caixa do modelo na pose de repouso, igual à do Model com
    // PreTransformVertices (mesma escala e orientação).
    const glm::vec3& boundsMin() const { return boundsMin_; }
    const glm::vec3& boundsMax() const { return boundsMax_; }

    const AnimationData& animation() const { return animation_; }

    // Clipe pelo nome curto ("Idle", "Walk", "Jump"), ou nullptr se não existir.
    const AnimationClip* findClip(const std::string& keyword) const {
        return animation_.findClip(keyword);
    }

private:
    struct Part {
        SkinnedMesh mesh;
        glm::vec3 color;
        std::shared_ptr<Texture> texture;
    };

    bool loadFromFile(const std::string& path);

    std::vector<Part> parts_;
    AnimationData animation_;
    bool loaded_ = false;
    glm::vec3 boundsMin_{0.0f};
    glm::vec3 boundsMax_{0.0f};
};
