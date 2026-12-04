#version 330 core

in vec2 vTexCoord;
in vec3 vColor;

uniform sampler2D uTexture;
uniform int uUseTexture;     // 1 = usa a textura, 0 = só as cores
uniform vec3 uMaterialColor; // cor do material (branco = não altera)

out vec4 FragColor;

void main() {
    // Cor final = cor do material x cor do vértice x textura (se houver).
    vec3 color = uMaterialColor * vColor;
    if (uUseTexture == 1) {
        color *= texture(uTexture, vTexCoord).rgb;
    }
    FragColor = vec4(color, 1.0);
}
