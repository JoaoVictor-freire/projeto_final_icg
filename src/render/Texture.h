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

    // Carrega uma imagem do disco (PNG, JPG, HDR...). Retorna false se o arquivo
    // não existir ou não puder ser lido. generateMipmaps = false desliga mipmaps
    // (útil para o panorama do céu).
    bool loadFromFile(const std::string& path, bool generateMipmaps = true);

    // Carrega uma imagem PNG/JPG que já está na memória (por exemplo, uma
    // textura embutida dentro de um arquivo .glb). size = tamanho em bytes.
    bool loadFromMemory(const unsigned char* data, int size);

    // Cria um xadrez de duas cores na memória, usado quando falta a imagem.
    void createCheckerboard(const glm::vec3& colorA, const glm::vec3& colorB);

    // Ativa esta textura na unidade única do pipeline fixo (GL_TEXTURE_2D).
    void bind() const;

private:
    // Envia a imagem lida pelo stb_image e libera a memória dela.
    // Retorna false se a leitura tiver falhado (pixels == nullptr).
    bool uploadDecodedImage(unsigned char* pixels, int width, int height, bool generateMipmaps);

    // Envia os pixels RGBA para a placa de vídeo e configura repetição e filtros.
    void upload(int width, int height, const unsigned char* pixels, bool generateMipmaps);

    unsigned int id_ = 0;
};
