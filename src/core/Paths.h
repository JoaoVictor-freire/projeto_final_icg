#pragma once

#include <string>

// Monta o caminho completo de um arquivo do projeto, como "shaders/basic.vert".
// FAZENDA_ROOT_DIR vem do CMake e aponta para a pasta do projeto, então o
// programa acha os arquivos não importa de qual pasta ele seja executado.
inline std::string projectPath(const std::string& relativePath) {
    return std::string(FAZENDA_ROOT_DIR) + "/" + relativePath;
}
