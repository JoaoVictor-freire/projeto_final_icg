#version 330 core

// Mesmos atributos de basic.vert, mais os ossos de cada vértice
// (mesma ordem da struct SkinnedVertex em SkinnedMesh.h)
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in vec3 aColor;
layout(location = 4) in ivec4 aBoneIds;     // até 4 ossos; -1 = posição sem uso
layout(location = 5) in vec4 aBoneWeights;  // peso de cada osso (somam 1)

const int MAX_BONES = 100;  // igual a kMaxBones em src/anim/Animator.h

uniform mat4 uModel;
uniform mat3 uNormalMatrix;
uniform mat4 uView;
uniform mat4 uProjection;
uniform mat4 uLightSpaceMatrix;
uniform mat4 uBoneMatrices[MAX_BONES];  // pose atual de cada osso (calculada pelo Animator)

out vec3 vWorldPosition;
out vec3 vNormal;
out vec2 vTexCoord;
out vec3 vColor;
out vec4 vLightSpacePosition;

void main() {
    // Skinning: o vértice segue a média ponderada das matrizes dos seus ossos.
    mat4 skin = mat4(0.0);
    float totalWeight = 0.0;
    for (int i = 0; i < 4; i++) {
        int id = aBoneIds[i];
        if (id >= 0 && id < MAX_BONES) {
            skin += uBoneMatrices[id] * aBoneWeights[i];
            totalWeight += aBoneWeights[i];
        }
    }
    if (totalWeight <= 0.0) {
        skin = mat4(1.0);  // vértice sem ossos: fica como está no arquivo
    }

    vec4 worldPosition = uModel * skin * vec4(aPosition, 1.0);
    vWorldPosition = worldPosition.xyz;
    // Os ossos só giram e têm escala uniforme, então mat3(skin) serve para
    // a normal; o tamanho dela é corrigido pelo normalize do fragment shader.
    vNormal = uNormalMatrix * (mat3(skin) * aNormal);
    vTexCoord = aTexCoord;
    vColor = aColor;
    vLightSpacePosition = uLightSpaceMatrix * worldPosition;
    gl_Position = uProjection * uView * worldPosition;
}
