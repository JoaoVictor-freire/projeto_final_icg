#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vColor;

// Material
uniform sampler2D uTexture;
uniform int uUseTexture;      // 1 = usa a textura, 0 = só as cores
uniform vec3 uMaterialColor;  // cor do material (branco = não altera)

// Luz (modelo de Blinn-Phong)
uniform vec3 uSunDirection;     // direção que aponta PARA o sol
uniform vec3 uSunColor;         // cor e intensidade do sol
uniform vec3 uSkyAmbient;       // luz ambiente que vem de cima (céu)
uniform vec3 uGroundAmbient;    // luz ambiente que vem de baixo (chão)
uniform float uSpecularStrength;
uniform float uShininess;       // quanto maior, menor e mais forte o brilho
uniform vec3 uCameraPosition;

out vec4 FragColor;

void main() {
    // 1. Cor da superfície = cor do material x cor do vértice x textura.
    //    A textura é sRGB: o OpenGL já converte para valores lineares ao ler.
    vec3 albedo = uMaterialColor * vColor;
    if (uUseTexture == 1) {
        albedo *= texture(uTexture, vTexCoord).rgb;
    }

    // 2. Normal. Alguns modelos têm faces de um lado só; vistas por trás,
    //    a normal é invertida para a face receber luz do lado visível.
    vec3 normal = normalize(vNormal);
    if (!gl_FrontFacing) {
        normal = -normal;
    }

    // 3. Ambiente: luz espalhada pelo céu. Faces viradas para cima recebem
    //    a cor do céu; viradas para baixo, a cor refletida pelo chão.
    float upFactor = normal.y * 0.5 + 0.5;
    vec3 ambient = mix(uGroundAmbient, uSkyAmbient, upFactor);

    // 4. Difusa: quanto mais a face olha para o sol, mais clara (lei de Lambert).
    vec3 toSun = normalize(uSunDirection);
    float diffuse = max(dot(normal, toSun), 0.0);

    // 5. Especular (Blinn-Phong): brilho onde o "meio-termo" entre a direção
    //    do sol e a da câmera coincide com a normal.
    vec3 toCamera = normalize(uCameraPosition - vWorldPosition);
    vec3 halfway = normalize(toSun + toCamera);
    float specular = 0.0;
    if (diffuse > 0.0) {
        specular = pow(max(dot(normal, halfway), 0.0), uShininess) * uSpecularStrength;
    }

    vec3 color = albedo * (ambient + uSunColor * diffuse) + uSunColor * specular;

    // 6. Correção de gama: as contas acima são lineares, mas o monitor
    //    espera valores em sRGB (aproximadamente potência 1/2.2).
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
