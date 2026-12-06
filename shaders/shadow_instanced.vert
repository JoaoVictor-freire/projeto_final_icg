#version 330 core

// Passo de sombra instanciado: cada instância fornece sua própria matriz de modelo
// nos locais 4..7; só a posição vista pelo sol importa.
layout(location = 0) in vec3 aPosition;
layout(location = 4) in mat4 aInstanceModel;

uniform mat4 uLightSpaceMatrix;  // projeção x visão do sol

void main() {
    gl_Position = uLightSpaceMatrix * aInstanceModel * vec4(aPosition, 1.0);
}
