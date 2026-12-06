#version 330 core

// Passo de sombra dos animais: o mesmo skinning de skinned.vert, para a
// sombra acompanhar a pose atual da animação.
layout(location = 0) in vec3 aPosition;
layout(location = 4) in ivec4 aBoneIds;
layout(location = 5) in vec4 aBoneWeights;

const int MAX_BONES = 100;  // igual a kMaxBones em src/anim/Animator.h

uniform mat4 uLightSpaceMatrix;
uniform mat4 uModel;
uniform mat4 uBoneMatrices[MAX_BONES];

void main() {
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
        skin = mat4(1.0);
    }
    gl_Position = uLightSpaceMatrix * uModel * skin * vec4(aPosition, 1.0);
}
