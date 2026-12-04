#version 330 core

// Atributos de cada vértice (mesma ordem da struct Vertex em Mesh.h)
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in vec3 aColor;

uniform mat4 uModel;       // posição, rotação e escala do objeto no mundo
uniform mat4 uView;        // ponto de vista da câmera
uniform mat4 uProjection;  // perspectiva

out vec2 vTexCoord;
out vec3 vColor;

void main() {
    vTexCoord = aTexCoord;
    vColor = aColor;
    // Objeto -> mundo -> câmera -> tela
    gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
}
