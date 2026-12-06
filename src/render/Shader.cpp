#include "render/Shader.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("não foi possível abrir o shader " + path);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// Compila um shader e, se der erro, mostra o arquivo e a mensagem do compilador.
unsigned int compileShader(GLenum type, const std::string& path) {
    std::string source = readFile(path);
    const char* code = source.c_str();

    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    int success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error("erro ao compilar " + path + ":\n" + log);
    }
    return shader;
}

}  // namespace

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath) {
    unsigned int vertexShader = compileShader(GL_VERTEX_SHADER, vertexPath);
    unsigned int fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentPath);

    // Liga os dois shaders em um único programa.
    program_ = glCreateProgram();
    glAttachShader(program_, vertexShader);
    glAttachShader(program_, fragmentShader);
    glLinkProgram(program_);

    // Depois de ligados, os shaders separados não são mais necessários.
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int success = 0;
    glGetProgramiv(program_, GL_LINK_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetProgramInfoLog(program_, sizeof(log), nullptr, log);
        glDeleteProgram(program_);
        throw std::runtime_error("erro ao ligar " + vertexPath + " e " + fragmentPath + ":\n" + log);
    }
}

Shader::~Shader() {
    glDeleteProgram(program_);
}

void Shader::use() const {
    glUseProgram(program_);
}

// glGetUniformLocation devolve -1 se o nome não existir no shader (ou se o
// compilador removeu a variável por não ser usada); nesse caso o OpenGL
// simplesmente ignora o valor enviado.
int Shader::uniformLocation(const std::string& name) const {
    auto found = uniformLocations_.find(name);
    if (found != uniformLocations_.end()) {
        return found->second;
    }
    int location = glGetUniformLocation(program_, name.c_str());
    uniformLocations_.emplace(name, location);
    return location;
}

void Shader::setInt(const std::string& name, int value) const {
    glUniform1i(uniformLocation(name), value);
}

void Shader::setFloat(const std::string& name, float value) const {
    glUniform1f(uniformLocation(name), value);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const {
    glUniform3fv(uniformLocation(name), 1, glm::value_ptr(value));
}

void Shader::setMat3(const std::string& name, const glm::mat3& value) const {
    glUniformMatrix3fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const {
    glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat4Array(const std::string& name, const std::vector<glm::mat4>& matrices) const {
    if (matrices.empty()) {
        return;
    }
    // As matrizes do std::vector ficam lado a lado na memória, no mesmo
    // formato que o OpenGL espera para um array de mat4.
    glUniformMatrix4fv(uniformLocation(name), static_cast<GLsizei>(matrices.size()), GL_FALSE,
                       glm::value_ptr(matrices[0]));
}
