#version 330 core

// Passo de sombra: só a posição importa. O resultado é a posição do
// vértice vista pelo sol (projeção ortográfica).
layout(location = 0) in vec3 aPosition;

uniform mat4 uLightSpaceMatrix;  // projeção x visão do sol
uniform mat4 uModel;

void main() {
    gl_Position = uLightSpaceMatrix * uModel * vec4(aPosition, 1.0);
}
