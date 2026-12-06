#include "scene/DayCycle.h"

#include <glm/common.hpp>
#include <glm/geometric.hpp>

#include <cmath>

#include "Config.h"

namespace {

// Direção horizontal (no chão) do sol, tirada de config::kSunDirection.
glm::vec3 sunAzimuth() {
    return glm::normalize(glm::vec3(config::kSunDirection.x, 0.0f, config::kSunDirection.z));
}

// Mistura uma cor entre dia, pôr do sol e noite, sempre em valores lineares.
glm::vec3 blendDayCycle(const glm::vec3& day, const glm::vec3& sunset, const glm::vec3& night,
                        float sunsetWeight, float nightWeight) {
    return glm::mix(glm::mix(day, sunset, sunsetWeight), night, nightWeight);
}

}  // namespace

float initialSunElevation() {
    // y do vetor unitário = sin(elevação).
    return std::asin(glm::normalize(config::kSunDirection).y);
}

glm::vec3 sunDirectionForElevation(float elevation) {
    // Coordenadas esféricas: cos(e) no plano do chão e sin(e) para cima.
    return std::cos(elevation) * sunAzimuth() + std::sin(elevation) * glm::vec3(0.0f, 1.0f, 0.0f);
}

SunLighting computeSunLighting(float elevation) {
    const float s = std::sin(elevation);

    // Três pesos suaves (smoothstep evita saltos de cor ao segurar J/K):
    //   sunUp:  luz do sol acesa (some logo abaixo do horizonte)
    //   sunset: 1 com o sol baixo, 0 com o sol alto
    //   night:  1 com o sol bem abaixo do horizonte
    const float sunUp = glm::smoothstep(-0.06f, 0.25f, s);
    const float sunset = 1.0f - glm::smoothstep(0.05f, 0.5f, s);
    const float night = 1.0f - glm::smoothstep(-0.18f, 0.04f, s);

    SunLighting light;
    light.direction = sunDirectionForElevation(elevation);
    light.sunColor = glm::mix(config::kSunColor, config::kSunsetColor, sunset) * sunUp;

    light.skyAmbient = blendDayCycle(config::kSkyAmbient, config::kSunsetSkyAmbient,
                                     config::kNightSkyAmbient, sunset, night);
    light.groundAmbient = blendDayCycle(config::kGroundAmbient, config::kSunsetGroundAmbient,
                                        config::kNightGroundAmbient, sunset, night);
    light.fogColor = blendDayCycle(config::kDayFogColor, config::kSunsetFogColor,
                                   config::kNightFogColor, sunset, night);
    light.skyTint = blendDayCycle(glm::vec3(1.0f), config::kSunsetSkyTint, config::kNightSkyTint,
                                  sunset, night);

    // A sombra some aos poucos enquanto o sol chega ao horizonte (s <= 0: nenhuma).
    light.shadowStrength = glm::smoothstep(0.0f, 0.15f, s);
    return light;
}
