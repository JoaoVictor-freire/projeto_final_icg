#pragma once

#include <glm/vec3.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "scene/Animal.h"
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

    // Avança os animais (reação à interação e, na etapa 8, passeio).
    void update(float deltaTime);

    void draw(const Shader& shader) const;

    // Todos os círculos de colisão da cena, nas posições atuais.
    std::vector<Circle> collisionCircles() const;

    // Animal com que a câmera pode interagir agora (o mais próximo, perto e
    // na direção da mira), ou nullptr se não houver nenhum.
    Animal* findInteractionTarget(const glm::vec3& cameraPosition, const glm::vec3& cameraFront);

    const std::vector<Animal*>& animals() const { return animals_; }

private:
    // Devolve o modelo pedido, carregando o arquivo só na primeira vez.
    std::shared_ptr<const Model> getModel(const std::string& relativePath);

    std::vector<std::unique_ptr<Entity>> entities_;
    // Os animais também estão em entities_ (que é dona deles); esta lista só
    // aponta para eles, para não ter que procurá-los a cada quadro.
    std::vector<Animal*> animals_;
    // Modelos já carregados, pelo caminho escrito no scene.txt.
    std::map<std::string, std::shared_ptr<const Model>> models_;
};
