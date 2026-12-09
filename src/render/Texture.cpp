#include "render/Texture.h"

#include "render/GL.h"

// Esta definição faz o stb_image incluir o código das funções aqui,
// e não só as declarações. Deve aparecer em um único .cpp do projeto.
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <vector>

Texture::~Texture() {
    if (id_ != 0) {
        glDeleteTextures(1, &id_);
    }
}

// Nas duas funções abaixo:
// - No OpenGL a coordenada v = 0 fica embaixo da imagem, mas os arquivos
//   começam pela linha de cima. Virar na leitura deixa a imagem em pé.
// - O último argumento (4) pede sempre 4 canais (RGBA): assim qualquer
//   arquivo chega no mesmo formato.

bool Texture::loadFromFile(const std::string& path, bool generateMipmaps) {
    stbi_set_flip_vertically_on_load(true);
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
    return uploadDecodedImage(pixels, width, height, generateMipmaps);
}

bool Texture::loadFromMemory(const unsigned char* data, int size) {
    stbi_set_flip_vertically_on_load(true);
    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* pixels = stbi_load_from_memory(data, size, &width, &height, &channels, 4);
    return uploadDecodedImage(pixels, width, height, true);
}

bool Texture::uploadDecodedImage(unsigned char* pixels, int width, int height,
                                 bool generateMipmaps) {
    if (!pixels) {
        return false;
    }
    upload(width, height, pixels, generateMipmaps);
    stbi_image_free(pixels);
    return true;
}

void Texture::createCheckerboard(const glm::vec3& colorA, const glm::vec3& colorB) {
    const int size = 64;        // imagem de 64 x 64 pixels
    const int squareSize = 32;  // 2 x 2 quadrados por repetição

    std::vector<unsigned char> pixels(size * size * 4);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            bool useA = ((x / squareSize) + (y / squareSize)) % 2 == 0;
            glm::vec3 color = useA ? colorA : colorB;

            int i = (y * size + x) * 4;
            pixels[i + 0] = static_cast<unsigned char>(color.r * 255.0f);
            pixels[i + 1] = static_cast<unsigned char>(color.g * 255.0f);
            pixels[i + 2] = static_cast<unsigned char>(color.b * 255.0f);
            pixels[i + 3] = 255;
        }
    }
    upload(size, size, pixels.data(), true);
}

void Texture::bind() const {
    glBindTexture(GL_TEXTURE_2D, id_);
}

void Texture::upload(int width, int height, const unsigned char* pixels, bool generateMipmaps) {
    if (id_ == 0) {
        glGenTextures(1, &id_);
    }
    glBindTexture(GL_TEXTURE_2D, id_);

    // Garante leitura byte a byte sem exigir alinhamento de 4 bytes por linha.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Mipmaps: cópias menores da imagem, usadas para o que está longe.
    // Sem elas o chão no horizonte fica cheio de "chuvisco".
    // No OpenGL 2.1, GL_GENERATE_MIPMAP deve ser definido antes de glTexImage2D.
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, generateMipmaps ? GL_TRUE : GL_FALSE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // REPEAT: coordenadas maiores que 1 repetem a imagem.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}
