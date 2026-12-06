#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

// Mapa de sombras direcional (Aula 10 - Sombreamento).
//
// Passo 1: a cena é desenhada do ponto de vista do sol num framebuffer
// (FBO) que só tem uma textura de profundidade: cada texel guarda a
// distância do sol até a superfície mais próxima.
// Passo 2: no desenho normal, cada fragmento é levado para o espaço do sol;
// se ele estiver mais longe que o valor guardado, outra coisa está na frente
// dele, ou seja, ele está na sombra.
class ShadowMap {
public:
    // Cria o FBO e a textura size x size. Lança std::runtime_error se o
    // framebuffer não ficar completo.
    explicit ShadowMap(int size);
    ~ShadowMap();

    ShadowMap(const ShadowMap&) = delete;
    ShadowMap& operator=(const ShadowMap&) = delete;

    // Começa o passo de profundidade: liga o FBO, ajusta o viewport ao
    // tamanho do mapa e limpa a profundidade.
    void beginPass() const;

    // Volta para o framebuffer da janela (0) com o viewport dela.
    void endPass(int fbWidth, int fbHeight) const;

    // Liga a textura de profundidade à unidade pedida (a 0 é a das cores).
    void bindDepthTexture(unsigned int unit) const;

    int size() const { return size_; }

    // Matriz projeção x visão do sol. Projeção ortográfica (raios paralelos,
    // como os de uma luz muito distante) cobrindo o centro da fazenda.
    static glm::mat4 computeLightSpaceMatrix(const glm::vec3& sunDirection);

private:
    int size_;
    unsigned int fbo_ = 0;
    unsigned int depthTexture_ = 0;
};
