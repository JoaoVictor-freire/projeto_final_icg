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
class SkinnedModel;

// Lista de entidades da fazenda, lida de um arquivo de texto (assets/scene.txt).
// Cada linha do arquivo: tipo modelo x y z rotY escala.
class Scene {
public:
    // Lê o arquivo da cena. Linhas com erro são avisadas no console e ignoradas.
    // Retorna false se o arquivo não puder ser aberto.
    bool load(const std::string& path);

    // Avança os animais (reação e passeio) e afasta os que se sobrepõem.
    void update(float deltaTime);

    // Desenha o cenário com staticShader (basic.vert) e os animais animados
    // com skinnedShader (skinned.vert). Os dois já devem ter câmera e luz definidas.
    void draw(const Shader& staticShader, const Shader& skinnedShader) const;

    // Passo de sombra: mesma divisão por shader, mas só a profundidade
    // (shadow.vert e shadow_skinned.vert, com uLightSpaceMatrix já definida).
    void drawShadow(const Shader& staticShadowShader, const Shader& skinnedShadowShader) const;

    // Todos os círculos de colisão da cena (estáticos em cache + animais na posição atual).
    const std::vector<Circle>& collisionCircles() const;

    // Animal com que a câmera pode interagir agora (o mais próximo, perto e
    // na direção da mira), ou nullptr se não houver nenhum.
    Animal* findInteractionTarget(const glm::vec3& cameraPosition, const glm::vec3& cameraFront);

    const std::vector<std::unique_ptr<Animal>>& animals() const { return animals_; }

private:
    // Devolve o modelo pedido, carregando o arquivo só na primeira vez.
    std::shared_ptr<const Model> getModel(const std::string& relativePath);
    // Mesmo cache para os modelos animados dos animais.
    std::shared_ptr<const SkinnedModel> getSkinnedModel(const std::string& relativePath);

    std::vector<std::unique_ptr<Entity>> objects_;  // cenário (tipo "objeto")
    std::vector<std::unique_ptr<Animal>> animals_;
    // Modelos já carregados, pelo caminho escrito no scene.txt.
    std::map<std::string, std::shared_ptr<const Model>> models_;
    std::map<std::string, std::shared_ptr<const SkinnedModel>> skinnedModels_;

    // Buffers reutilizados entre quadros para evitar alocações de heap no loop principal.
    std::vector<Circle> staticCollisionCircles_;
    mutable std::vector<Circle> collisionCirclesBuffer_;
    std::vector<glm::vec2> animalPositionsBuffer_;
    std::vector<float> animalRadiiBuffer_;
    std::vector<glm::vec2> animalHomesBuffer_;
};
