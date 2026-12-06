#version 330 core

// Atributos de cada vértice (mesma ordem da struct Vertex em Mesh.h)
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in vec3 aColor;

uniform mat4 uModel;         // posição, rotação e escala do objeto no mundo
uniform mat3 uNormalMatrix;  // gira as normais junto com o objeto
uniform mat4 uView;          // ponto de vista da câmera
uniform mat4 uProjection;    // perspectiva
uniform mat4 uLightSpaceMatrix;  // mundo -> espaço do sol (mapa de sombras)

out vec3 vWorldPosition;  // posição do ponto no mundo (para o brilho especular)
out vec3 vNormal;         // normal no mundo (para a iluminação)
out vec2 vTexCoord;
out vec3 vColor;
out vec4 vLightSpacePosition;  // posição vista pelo sol, para a sombra

void main() {
    vec4 worldPosition = uModel * vec4(aPosition, 1.0);
    vWorldPosition = worldPosition.xyz;
    vNormal = uNormalMatrix * aNormal;
    vTexCoord = aTexCoord;
    vColor = aColor;
    vLightSpacePosition = uLightSpaceMatrix * worldPosition;
    // Mundo -> câmera -> tela
    gl_Position = uProjection * uView * worldPosition;
}
