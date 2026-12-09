#pragma once

#include <glm/vec3.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "scene/Animal.h"
#include "scene/Door.h"
#include "scene/Entity.h"

class Model;
class SkinnedModel;

// Alvo atual na mira do jogador para interação com a tecla E (animal ou porta).
struct InteractionTarget {
    Animal* animal = nullptr;
    Door* door = nullptr;
    std::string prompt;  // aviso para o título da janela, ou vazio quando indisponível
};

// Lista de entidades da fazenda, lida de um arquivo de texto (assets/scene.txt).
// Cada linha do arquivo: tipo modelo x y z rotY escala [abertura].
class Scene {
public:
    // Lê o arquivo da cena. Linhas com erro são avisadas no console e ignoradas.
    // Retorna false se o arquivo não puder ser aberto.
    bool load(const std::string& path);

    // Avança portas e animais (reação, passeio, separação e bloqueio por paredes).
    void update(float deltaTime);

    // Desenha os objetos estáticos, portas articuladas e animais no pipeline fixo.
    void draw() const;

    // Desenha apenas a geometria dos objetos, portas e animais (sombras planas).
    void drawGeometry() const;

    // Todos os círculos de colisão da cena (estáticos + portas fechadas + animais).
    const std::vector<Circle>& collisionCircles() const;

    // Alvo mais próximo (animal ou porta) dentro da distância e do cone da mira.
    InteractionTarget findInteractionTarget(const glm::vec3& cameraPosition,
                                            const glm::vec3& cameraFront);

    const std::vector<std::unique_ptr<Animal>>& animals() const { return animals_; }
    const std::vector<std::unique_ptr<Door>>& doors() const { return doors_; }
    const std::vector<glm::vec3>& pointLightPositions() const { return pointLightPositions_; }

private:
    // Preenche out com os obstáculos estáticos e as portas que ainda bloqueiam passagem.
    void fillWorldObstacles(std::vector<Circle>& out) const;

    // Devolve o modelo pedido, carregando o arquivo só na primeira vez.
    std::shared_ptr<const Model> getModel(const std::string& relativePath);
    // Mesmo cache para os modelos animados dos animais.
    std::shared_ptr<const SkinnedModel> getSkinnedModel(const std::string& relativePath);

    std::vector<std::unique_ptr<Entity>> objects_;  // cenário estático (tipo "objeto")
    std::vector<std::unique_ptr<Door>> doors_;      // portas articuladas (tipo "porta")
    std::vector<std::unique_ptr<Animal>> animals_;
    std::vector<glm::vec3> pointLightPositions_;    // luzes pontuais dos lampiões internos
    // Modelos já carregados, pelo caminho escrito no scene.txt.
    std::map<std::string, std::shared_ptr<const Model>> models_;
    std::map<std::string, std::shared_ptr<const SkinnedModel>> skinnedModels_;

    // Buffers reutilizados entre quadros para evitar alocações de heap no loop principal.
    std::vector<Circle> staticCollisionCircles_;
    mutable std::vector<Circle> collisionCirclesBuffer_;
    std::vector<Circle> animalObstacleBuffer_;
    std::vector<glm::vec2> interactionPositionsBuffer_;
    std::vector<glm::vec2> animalPositionsBuffer_;
    std::vector<float> animalRadiiBuffer_;
    std::vector<glm::vec2> animalHomesBuffer_;
};
