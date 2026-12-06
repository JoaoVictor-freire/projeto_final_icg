#include "render/ShadowMap.h"

#include <glad/gl.h>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <stdexcept>

ShadowMap::ShadowMap(int size) : size_(size) {
    // Textura só de profundidade (24 bits), sem dados iniciais.
    glGenTextures(1, &depthTexture_);
    glBindTexture(GL_TEXTURE_2D, depthTexture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size_, size_, 0, GL_DEPTH_COMPONENT,
                 GL_FLOAT, nullptr);
    // NEAREST: o PCF do shader já faz a média de 3x3 texels.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // Fora do mapa, a borda vale profundidade 1.0 (a mais longe): nada ali
    // fica "atrás" de alguma coisa, então nunca aparece sombra falsa.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glGenFramebuffers(1, &fbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture_, 0);
    // Sem textura de cor: avisa o OpenGL que não há nada para desenhar ou ler em cor.
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!complete) {
        throw std::runtime_error("framebuffer do mapa de sombras incompleto");
    }
}

ShadowMap::~ShadowMap() {
    glDeleteFramebuffers(1, &fbo_);
    glDeleteTextures(1, &depthTexture_);
}

void ShadowMap::beginPass() const {
    glBindFramebuffer(GL_FRAMEBUFFER, fbo_);
    glViewport(0, 0, size_, size_);
    glClear(GL_DEPTH_BUFFER_BIT);
}

void ShadowMap::endPass(int fbWidth, int fbHeight) const {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, fbWidth, fbHeight);
}

void ShadowMap::bindDepthTexture(unsigned int unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, depthTexture_);
    glActiveTexture(GL_TEXTURE0);  // as outras texturas continuam usando a unidade 0
}

glm::mat4 ShadowMap::computeLightSpaceMatrix(const glm::vec3& sunDirection) {
    const glm::vec3 target(0.0f, 0.0f, -10.0f);  // centro da área da fazenda
    const glm::vec3 toSun = glm::normalize(sunDirection);
    // O "olho" do sol fica a 65 unidades do centro, na direção do sol: assim
    // a direção de visão é exatamente -toSun (raios paralelos ao do shader).
    const glm::vec3 eye = target + toSun * 65.0f;
    // lookAt não funciona se "up" for paralelo à direção de visão (sol a pino).
    const glm::vec3 up = std::fabs(toSun.y) > 0.99f ? glm::vec3(0.0f, 0.0f, -1.0f)
                                                     : glm::vec3(0.0f, 1.0f, 0.0f);
    glm::mat4 view = glm::lookAt(eye, target, up);
    // Caixa de 96 x 96 unidades e profundidade de 1 a 140 a partir do sol.
    glm::mat4 projection = glm::ortho(-48.0f, 48.0f, -48.0f, 48.0f, 1.0f, 140.0f);
    return projection * view;
}
