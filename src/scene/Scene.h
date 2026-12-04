#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "scene/Entity.h"

class Model;
class Shader;

// Lista de entidades da fazenda, lida de um arquivo de texto (assets/scene.txt).
// Cada linha do arquivo: tipo modelo x y z rotY escala.
class Scene {
public:
    // Lê o arquivo da cena. Linhas com erro são avisadas no console e ignoradas.
    // Retorna false se o arquivo não puder ser aberto.
    bool load(const std::string& path);

    void draw(const Shader& shader) const;

    // Todos os círculos de colisão da cena, nas posições atuais.
    std::vector<Circle> collisionCircles() const;

private:
    // Devolve o modelo pedido, carregando o arquivo só na primeira vez.
    std::shared_ptr<const Model> getModel(const std::string& relativePath);

    std::vector<std::unique_ptr<Entity>> entities_;
    // Modelos já carregados, pelo caminho escrito no scene.txt.
    std::map<std::string, std::shared_ptr<const Model>> models_;
};
