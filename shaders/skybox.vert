#version 330 core

layout(location = 0) in vec3 aPosition;

uniform mat4 uView;        // só a rotação da câmera, sem a posição
uniform mat4 uProjection;

out vec3 vDirection;

void main() {
    // O cubo está centrado na câmera: cada ponto dele é uma direção de olhar.
    vDirection = aPosition;
    vec4 position = uProjection * uView * vec4(aPosition, 1.0);
    // z = w: depois da divisão por w a profundidade vira 1.0, a maior possível,
    // então o céu fica atrás de tudo.
    gl_Position = position.xyww;
}
