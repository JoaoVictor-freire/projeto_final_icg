#version 330 core

in vec3 vDirection;

uniform sampler2D uSky;  // foto panorâmica 360° (equirretangular)
// Escurece/colore o céu no pôr do sol e à noite (1 = foto original).
uniform vec3 uSkyTint = vec3(1.0);

out vec4 FragColor;

const float PI = 3.14159265;

void main() {
    vec3 direction = normalize(vDirection);
    // Converte a direção em coordenadas da foto: u é o ângulo em volta
    // (longitude) e v é a altura (latitude), ambos de 0 a 1.
    float u = atan(direction.z, direction.x) / (2.0 * PI) + 0.5;
    float v = asin(clamp(direction.y, -1.0, 1.0)) / PI + 0.5;
    // textureLod com nível 0 (sem mipmap) evita uma linha visível no ponto
    // em que u passa de 1 para 0.
    // Tingir em valores lineares (antes da gama) mantém as cores coerentes com o basic.frag.
    vec3 color = textureLod(uSky, vec2(u, v), 0.0).rgb * uSkyTint;
    // A textura é lida em valores lineares; volta para sRGB, como no basic.frag.
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
