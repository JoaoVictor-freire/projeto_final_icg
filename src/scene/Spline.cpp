#include "scene/Spline.h"

#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

CatmullRomSpline::CatmullRomSpline(std::vector<glm::vec3> controlPoints, bool closed)
    : controlPoints_(std::move(controlPoints)), closed_(closed) {}

void CatmullRomSpline::segmentPoints(float t, glm::vec3& p0, glm::vec3& p1, glm::vec3& p2,
                                     glm::vec3& p3, float& u) const {
    const int n = static_cast<int>(controlPoints_.size());
    if (closed_) {
        float wrapped = t - std::floor(t);
        if (wrapped >= 1.0f) {
            wrapped = 0.0f;
        }
        float scaled = wrapped * static_cast<float>(n);
        int seg = static_cast<int>(std::floor(scaled)) % n;
        u = scaled - std::floor(scaled);

        p0 = controlPoints_[(seg - 1 + n) % n];
        p1 = controlPoints_[seg];
        p2 = controlPoints_[(seg + 1) % n];
        p3 = controlPoints_[(seg + 2) % n];
    } else {
        float clamped = std::clamp(t, 0.0f, 1.0f);
        int numSegs = n - 1;
        float scaled = clamped * static_cast<float>(numSegs);
        int seg = std::min(static_cast<int>(std::floor(scaled)), numSegs - 1);
        u = scaled - static_cast<float>(seg);

        auto at = [&](int idx) -> const glm::vec3& {
            return controlPoints_[std::clamp(idx, 0, n - 1)];
        };
        p0 = at(seg - 1);
        p1 = at(seg);
        p2 = at(seg + 1);
        p3 = at(seg + 2);
    }
}

glm::vec3 CatmullRomSpline::evaluate(float t) const {
    if (controlPoints_.size() < 4) {
        return controlPoints_.empty() ? glm::vec3(0.0f) : controlPoints_.front();
    }

    glm::vec3 p0, p1, p2, p3;
    float u = 0.0f;
    segmentPoints(t, p0, p1, p2, p3, u);

    float u2 = u * u;
    float u3 = u2 * u;

    return 0.5f * ((2.0f * p1) + (-p0 + p2) * u +
                   (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * u2 +
                   (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * u3);
}

glm::vec3 CatmullRomSpline::tangent(float t) const {
    const glm::vec3 fallback(0.0f, 0.0f, -1.0f);
    if (controlPoints_.size() < 4) {
        return fallback;
    }

    glm::vec3 p0, p1, p2, p3;
    float u = 0.0f;
    segmentPoints(t, p0, p1, p2, p3, u);

    float u2 = u * u;
    glm::vec3 deriv = 0.5f * ((-p0 + p2) + 2.0f * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * u +
                              3.0f * (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * u2);

    float len = glm::length(deriv);
    if (len < 1e-6f || !std::isfinite(len)) {
        return fallback;
    }
    return deriv / len;
}
