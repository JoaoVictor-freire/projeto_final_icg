#pragma once

#include <glm/vec3.hpp>

#include <string>

// Imagem 2D enviada para a placa de vídeo. Repete-se quando as coordenadas
// de textura passam de 1 (usado no chão).
class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // Carrega uma imagem do disco (PNG, JPG...). Retorna false se o arquivo
    // não existir ou não puder ser lido.
    bool loadFromFile(const std::string& path);

    // Cria um xadrez de duas cores na memória, usado quando falta a imagem.
    void createCheckerboard(const glm::vec3& colorA, const glm::vec3& colorB);

    // Liga a textura a uma unidade de textura (0, 1, 2...) para o shader ler.
    void bind(unsigned int unit = 0) const;

private:
    // Envia os pixels RGBA para a placa de vídeo e configura repetição e filtros.
    void upload(int width, int height, const unsigned char* pixels);

    unsigned int id_ = 0;
};
