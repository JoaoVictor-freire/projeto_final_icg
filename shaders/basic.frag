#version 330 core

in vec3 vWorldPosition;
in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vColor;
in vec4 vLightSpacePosition;

// Material
uniform sampler2D uTexture;   // unidade 0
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

// Sombra do sol (Aula 10)
uniform sampler2D uShadowMap;          // unidade 1: profundidade vista pelo sol
uniform int uEnableShadows = 1;
uniform float uShadowStrength = 1.0;   // 0 com o sol no horizonte ou à noite

// Lanterna presa à câmera (Aula 09: spotlight)
uniform int uSpotEnabled = 0;
uniform vec3 uSpotPosition;
uniform vec3 uSpotDirection;     // para onde a lanterna aponta (unitário)
uniform vec3 uSpotColor;
uniform float uSpotCutOff;       // cos do ângulo interno: luz cheia dentro dele
uniform float uSpotOuterCutOff;  // cos do ângulo externo: nenhuma luz fora dele

// Luzes pontuais internas dos lampiões (Aula 09: point lights)
const int MAX_POINT_LIGHTS = 4;
uniform int uPointLightCount = 0;
uniform vec3 uPointLightPositions[MAX_POINT_LIGHTS];
uniform vec3 uPointLightColors[MAX_POINT_LIGHTS];

// Neblina linear (Aula 11)
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;

out vec4 FragColor;

// Fração do fragmento que está na sombra (0 = iluminado, 1 = sombra total).
float computeShadow(vec3 normal, vec3 toSun) {
    // Divisão perspectiva (com ortográfica w = 1, mas fica correto em geral)
    // e mudança de [-1, 1] (NDC) para [0, 1] (texturas e profundidade).
    vec3 projCoords = vLightSpacePosition.xyz / vLightSpacePosition.w;
    projCoords = projCoords * 0.5 + 0.5;
    // Fora da caixa do sol: não há informação, então não há sombra.
    if (projCoords.z > 1.0 || any(lessThan(projCoords.xy, vec2(0.0))) ||
        any(greaterThan(projCoords.xy, vec2(1.0)))) {
        return 0.0;
    }

    // Bias contra "acne de sombra" (a superfície fazendo sombra nela mesma):
    // maior em faces inclinadas em relação ao sol, onde um texel do mapa
    // cobre uma faixa maior de profundidades.
    float bias = max(0.0025 * (1.0 - dot(normal, toSun)), 0.0005);

    // PCF 3x3: compara com os 9 texels vizinhos e tira a média, o que
    // suaviza a borda serrilhada da sombra.
    vec2 texelSize = 1.0 / vec2(textureSize(uShadowMap, 0));
    float shadow = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            float closestDepth = texture(uShadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (projCoords.z - bias > closestDepth) ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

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

    // 6. Sombra: só o sol é bloqueado; ambiente e lanterna continuam.
    float shadow = 0.0;
    if (uEnableShadows == 1 && uShadowStrength > 0.0 && diffuse > 0.0) {
        shadow = computeShadow(normal, toSun) * uShadowStrength;
    }
    vec3 sun = uSunColor * (albedo * diffuse + specular) * (1.0 - shadow);

    // 7. Lanterna: cone suave entre o ângulo interno e o externo,
    //    atenuação quadrática com a distância e Blinn-Phong próprio.
    vec3 spot = vec3(0.0);
    if (uSpotEnabled == 1) {
        vec3 toSpot = uSpotPosition - vWorldPosition;
        float distance = length(toSpot);
        vec3 toLight = toSpot / max(distance, 1e-4);
        // theta = cosseno do ângulo entre o raio e o eixo da lanterna.
        float theta = dot(-toLight, normalize(uSpotDirection));
        float cone = clamp((theta - uSpotOuterCutOff) / (uSpotCutOff - uSpotOuterCutOff), 0.0, 1.0);
        float attenuation = 1.0 / (1.0 + 0.07 * distance + 0.017 * distance * distance);
        float spotDiffuse = max(dot(normal, toLight), 0.0);
        float spotSpecular = 0.0;
        if (spotDiffuse > 0.0) {
            vec3 spotHalfway = normalize(toLight + toCamera);
            spotSpecular = pow(max(dot(normal, spotHalfway), 0.0), uShininess) * uSpecularStrength;
        }
        spot = uSpotColor * (albedo * spotDiffuse + spotSpecular) * cone * attenuation;
    }

    // 8. Luzes pontuais (lampiões internos): mesma equação Blinn-Phong da
    //    lanterna, sem cone e com atenuação quadrática localizada (~6-8 m).
    vec3 pointLights = vec3(0.0);
    int pointCount = clamp(uPointLightCount, 0, MAX_POINT_LIGHTS);
    for (int i = 0; i < pointCount; i++) {
        vec3 toPoint = uPointLightPositions[i] - vWorldPosition;
        float distance = length(toPoint);
        vec3 toLight = toPoint / max(distance, 1e-4);
        float attenuation = 1.0 / (1.0 + 0.28 * distance + 0.32 * distance * distance);
        float pointDiffuse = max(dot(normal, toLight), 0.0);
        float pointSpecular = 0.0;
        if (pointDiffuse > 0.0) {
            vec3 pointHalfway = normalize(toLight + toCamera);
            pointSpecular = pow(max(dot(normal, pointHalfway), 0.0), uShininess) * uSpecularStrength;
        }
        pointLights += uPointLightColors[i] * (albedo * pointDiffuse + pointSpecular) * attenuation;
    }

    vec3 color = albedo * ambient + sun + spot + pointLights;

    // 9. Neblina: mistura com a cor da neblina conforme a distância da
    //    câmera. Feita em valores lineares, antes da correção de gama.
    float fog = smoothstep(uFogStart, uFogEnd, length(uCameraPosition - vWorldPosition));
    color = mix(color, uFogColor, fog);

    // 10. Correção de gama: as contas acima são lineares, mas o monitor
    //     espera valores em sRGB (aproximadamente potência 1/2.2).
    FragColor = vec4(pow(color, vec3(1.0 / 2.2)), 1.0);
}
