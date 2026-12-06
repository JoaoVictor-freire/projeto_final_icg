#include "scene/Scene.h"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "Config.h"
#include "core/Paths.h"
#include "render/Model.h"
#include "render/Shader.h"
#include "render/SkinnedModel.h"
#include "scene/Interaction.h"
#include "scene/Wander.h"

namespace {

template <typename ModelType>
std::shared_ptr<const ModelType> loadCachedModel(
    std::map<std::string, std::shared_ptr<const ModelType>>& cache,
    const std::string& relativePath) {
    auto found = cache.find(relativePath);
    if (found != cache.end()) {
        return found->second;
    }
    auto model = std::make_shared<const ModelType>(
        projectPath(std::string(config::kAssetsDir) + "/" + relativePath));
    cache.emplace(relativePath, model);
    return model;
}

}  // namespace

bool Scene::load(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "Aviso: arquivo da cena %s não encontrado; a fazenda ficará vazia.\n",
                     path.c_str());
        return false;
    }

    objects_.clear();
    animals_.clear();
    staticCollisionCircles_.clear();
    int lineNumber = 0;
    std::string line;
    while (std::getline(file, line)) {
        lineNumber++;
        // Tudo o que vem depois de # é comentário.
        line = line.substr(0, line.find('#'));

        std::istringstream fields(line);
        std::string type;
        if (!(fields >> type)) {
            continue;  // linha vazia
        }

        std::string modelPath;
        float x = 0.0f, y = 0.0f, z = 0.0f, rotationY = 0.0f, scale = 1.0f;
        if (!(fields >> modelPath >> x >> y >> z >> rotationY >> scale)) {
            std::fprintf(stderr,
                         "Aviso: %s, linha %d: esperado \"tipo modelo x y z rotY escala\"; "
                         "linha ignorada.\n",
                         path.c_str(), lineNumber);
            continue;
        }

        glm::vec3 position(x, y, z);
        if (type == "objeto") {
            objects_.push_back(
                std::make_unique<Entity>(getModel(modelPath), position, rotationY, scale));
        } else {
            // Qualquer outro tipo é um animal; o tipo é o nome dele e também
            // escolhe o som (assets/sounds/<tipo>.wav).
            std::string soundPath = projectPath(std::string(config::kSoundsDir) + "/" + type + ".wav");
            // Com esqueleto, o animal é animado; se o arquivo não tiver ossos
            // ou não abrir, fica estático (ou vira o cubo magenta do Model).
            std::shared_ptr<const SkinnedModel> skinned = getSkinnedModel(modelPath);
            if (skinned->isLoaded()) {
                animals_.push_back(std::make_unique<Animal>(type, soundPath, skinned, position,
                                                            rotationY, scale));
            } else {
                animals_.push_back(std::make_unique<Animal>(type, soundPath, getModel(modelPath),
                                                            position, rotationY, scale));
            }
        }
    }

    // Pré-calcula os círculos de colisão dos objetos estáticos uma única vez
    // e reserva os buffers reutilizados a cada quadro.
    for (const auto& object : objects_) {
        std::vector<Circle> entityCircles = object->collisionCircles();
        staticCollisionCircles_.insert(staticCollisionCircles_.end(), entityCircles.begin(),
                                       entityCircles.end());
    }
    collisionCirclesBuffer_.reserve(staticCollisionCircles_.size() + animals_.size() * 2);
    animalPositionsBuffer_.reserve(animals_.size());
    animalRadiiBuffer_.assign(animals_.size(), config::kAnimalSeparationRadius);
    animalHomesBuffer_.clear();
    animalHomesBuffer_.reserve(animals_.size());
    for (const auto& animal : animals_) {
        animalHomesBuffer_.push_back(animal->home());
    }

    std::printf("Cena carregada: %s (%zu objetos, %zu animais, %zu modelos diferentes)\n",
                path.c_str(), objects_.size(), animals_.size(), models_.size() + skinnedModels_.size());
    return true;
}

void Scene::update(float deltaTime) {
    for (const auto& animal : animals_) {
        animal->update(deltaTime);
    }

    // Separação: dois animais não ocupam o mesmo lugar. Cada um é um círculo
    // no chão; os sobrepostos são empurrados para lados opostos, sem sair do
    // raio de passeio em volta da posição inicial (então não saem do curral).
    animalPositionsBuffer_.clear();
    for (const auto& animal : animals_) {
        animalPositionsBuffer_.push_back(glm::vec2(animal->position().x, animal->position().z));
    }
    separatePositions(animalPositionsBuffer_, animalRadiiBuffer_, animalHomesBuffer_,
                      config::kAnimalWanderRadius);
    for (std::size_t i = 0; i < animals_.size(); i++) {
        animals_[i]->setPositionXZ(animalPositionsBuffer_[i]);
    }
}

Animal* Scene::findInteractionTarget(const glm::vec3& cameraPosition,
                                     const glm::vec3& cameraFront) {
    animalPositionsBuffer_.clear();
    for (const auto& animal : animals_) {
        animalPositionsBuffer_.push_back(glm::vec2(animal->position().x, animal->position().z));
    }
    int index = chooseInteractionTarget(animalPositionsBuffer_,
                                        glm::vec2(cameraPosition.x, cameraPosition.z),
                                        glm::vec2(cameraFront.x, cameraFront.z),
                                        config::kInteractionDistance, config::kInteractionAngle);
    return index >= 0 ? animals_[index].get() : nullptr;
}

void Scene::draw(const Shader& staticShader, const Shader& skinnedShader) const {
    // Agrupa por shader para trocar de programa só duas vezes por quadro.
    staticShader.use();
    for (const auto& object : objects_) {
        object->draw(staticShader);
    }
    for (const auto& animal : animals_) {
        if (!animal->isAnimated()) {
            animal->draw(staticShader);
        }
    }

    skinnedShader.use();
    for (const auto& animal : animals_) {
        if (animal->isAnimated()) {
            animal->draw(skinnedShader);
        }
    }
}

void Scene::drawShadow(const Shader& staticShadowShader, const Shader& skinnedShadowShader) const {
    staticShadowShader.use();
    for (const auto& object : objects_) {
        object->drawDepth(staticShadowShader);
    }
    for (const auto& animal : animals_) {
        if (!animal->isAnimated()) {
            animal->drawDepth(staticShadowShader);
        }
    }

    skinnedShadowShader.use();
    for (const auto& animal : animals_) {
        if (animal->isAnimated()) {
            animal->drawDepth(skinnedShadowShader);
        }
    }
}

const std::vector<Circle>& Scene::collisionCircles() const {
    collisionCirclesBuffer_ = staticCollisionCircles_;
    for (const auto& animal : animals_) {
        std::vector<Circle> entityCircles = animal->collisionCircles();
        collisionCirclesBuffer_.insert(collisionCirclesBuffer_.end(), entityCircles.begin(),
                                       entityCircles.end());
    }
    return collisionCirclesBuffer_;
}

std::shared_ptr<const Model> Scene::getModel(const std::string& relativePath) {
    return loadCachedModel(models_, relativePath);
}

std::shared_ptr<const SkinnedModel> Scene::getSkinnedModel(const std::string& relativePath) {
    return loadCachedModel(skinnedModels_, relativePath);
}
