#pragma once

#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

#include <string>
#include <unordered_map>
#include <vector>

// Programa de shader: um vertex shader (posiciona os vértices na tela)
// e um fragment shader (calcula a cor de cada pixel).
class Shader {
public:
    // Lê, compila e liga os dois arquivos. Se houver erro, lança
    // std::runtime_error com a mensagem do compilador de GLSL.
    Shader(const std::string& vertexPath, const std::string& fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Ativa este programa para os próximos desenhos.
    void use() const;

    // Enviam valores para as variáveis "uniform" do shader ativo.
    void setInt(const std::string& name, int value) const;
    void setFloat(const std::string& name, float value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setMat3(const std::string& name, const glm::mat3& value) const;
    void setMat4(const std::string& name, const glm::mat4& value) const;
    // Envia um vetor de matrizes (ex.: uBoneMatrices) em uma única chamada.
    void setMat4Array(const std::string& name, const std::vector<glm::mat4>& matrices) const;

private:
    int uniformLocation(const std::string& name) const;

    unsigned int program_ = 0;
    // Cache das localizações de uniforms para evitar chamadas repetidas de
    // glGetUniformLocation no driver a cada objeto e a cada quadro.
    mutable std::unordered_map<std::string, int> uniformLocations_;
};
