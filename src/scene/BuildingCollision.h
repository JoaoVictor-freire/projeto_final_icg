#pragma once

#include <glm/vec2.hpp>

#include <string>
#include <vector>

// Retângulo 2D no plano XZ nas coordenadas locais do modelo .obj (antes da escala).
struct LocalBoxXZ {
    glm::vec2 min;
    glm::vec2 max;
};

// Verifica se um caminho termina com o sufixo dado (ex.: "House_1_Open.obj").
inline bool pathEndsWith(const std::string& path, const std::string& suffix) {
    return path.size() >= suffix.size() &&
           path.compare(path.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Segmentos de parede oca (e volumes adjacentes fechados) das construções
// acessíveis (*_Open.obj). Cobrem a espessura entre a parede externa e o
// revestimento interno, deixando o vão livre entre os batentes da porta.
inline std::vector<LocalBoxXZ> openBuildingCollisionBoxes(const std::string& modelPath) {
    if (pathEndsWith(modelPath, "House_1_Open.obj")) {
        // Paredes entre o externo (±0.777, ±0.834) e o interno (±0.632, -0.665..0.649),
        // com vão frontal (+Z) livre entre os batentes X = -0.176 e X = +0.176.
        return {
            {{-0.777f, -0.834f}, {0.777f, -0.665f}},   // parede traseira (-Z)
            {{-0.777f, -0.834f}, {-0.632f, 0.834f}},   // parede esquerda (-X)
            {{0.632f, -0.834f}, {0.777f, 0.834f}},     // parede direita (+X)
            {{-0.777f, 0.649f}, {-0.176f, 0.834f}},    // frente à esquerda da porta
            {{0.176f, 0.649f}, {0.777f, 0.834f}},      // frente à direita da porta
        };
    }

    if (pathEndsWith(modelPath, "Stable_Open.obj")) {
        // Ala esquerda acessível (interno X em [-3.236, -0.800], Z em [-0.745, 0.390]),
        // com porta lateral (-X) entre Z = -0.345 e Z = +0.006, mais os volumes
        // fechados da ala direita e das baias cercadas frontais.
        return {
            {{-3.426f, -0.838f}, {-0.713f, -0.745f}},  // fundo da ala esquerda (-Z)
            {{-3.426f, 0.390f}, {-0.713f, 0.480f}},    // frente da ala esquerda (+Z)
            {{-0.800f, -0.838f}, {-0.713f, 0.480f}},   // divisória interna (+X)
            {{-3.426f, -0.838f}, {-3.236f, -0.345f}},  // parede -X atrás da porta
            {{-3.426f, 0.006f}, {-3.236f, 0.480f}},    // parede -X à frente da porta
            {{-0.753f, -0.850f}, {0.790f, 1.750f}},    // ala direita fechada
            {{-3.220f, 0.480f}, {-0.753f, 1.220f}},    // baias externas cercadas
        };
    }

    if (pathEndsWith(modelPath, "Mill_Open.obj")) {
        // Quarto central (interno X em [-0.626, 0.637], Z em [-0.665, 0.649]),
        // com vão frontal (+Z) entre X = -0.170 e X = +0.182, mais os dois telheiros laterais.
        return {
            {{-0.771f, -0.834f}, {0.782f, -0.665f}},   // parede traseira (-Z)
            {{-0.771f, -0.834f}, {-0.626f, 0.834f}},   // parede esquerda (-X)
            {{0.637f, -0.834f}, {0.782f, 0.834f}},     // parede direita (+X)
            {{-0.771f, 0.649f}, {-0.170f, 0.834f}},    // frente à esquerda da porta
            {{0.182f, 0.649f}, {0.782f, 0.834f}},      // frente à direita da porta
            {{-1.660f, -0.880f}, {-0.771f, 0.930f}},   // telheiro lateral esquerdo
            {{0.782f, -0.880f}, {1.670f, 0.930f}},     // telheiro lateral direito
        };
    }

    return {};
}
