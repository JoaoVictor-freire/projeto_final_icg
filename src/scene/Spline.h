#pragma once

#include <glm/vec3.hpp>

#include <cstddef>
#include <vector>

// Spline cúbica paramétrica de Catmull-Rom uniforme (Aula 12 - Curvas paramétricas).
// Passa exatamente por todos os pontos de controle e permite avaliar posição e
// tangente analítica em t no intervalo [0, 1).
class CatmullRomSpline {
public:
    explicit CatmullRomSpline(std::vector<glm::vec3> controlPoints = {}, bool closed = true);

    // Avalia a posição na curva para t em [0, 1). Em curvas fechadas, t faz wrap módulo 1.
    glm::vec3 evaluate(float t) const;

    // Tangente unitária (derivada analítica normalizada) em t.
    // Retorna (0, 0, -1) se a derivada for nula ou houver menos de 4 pontos.
    glm::vec3 tangent(float t) const;

    const std::vector<glm::vec3>& controlPoints() const { return controlPoints_; }
    bool closed() const { return closed_; }
    std::size_t size() const { return controlPoints_.size(); }

private:
    void segmentPoints(float t, glm::vec3& p0, glm::vec3& p1, glm::vec3& p2, glm::vec3& p3,
                       float& u) const;

    std::vector<glm::vec3> controlPoints_;
    bool closed_ = true;
};
