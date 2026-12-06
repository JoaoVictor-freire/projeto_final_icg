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

bool Scene::load(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "Aviso: arquivo da cena %s não encontrado; a fazenda ficará vazia.\n",
                     path.c_str());
        return false;
    }

    objects_.clear();
    animals_.clear();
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
    std::vector<glm::vec2> positions;
    std::vector<float> radii;
    std::vector<glm::vec2> homes;
    positions.reserve(animals_.size());
    radii.reserve(animals_.size());
    homes.reserve(animals_.size());
    for (const auto& animal : animals_) {
        positions.push_back(glm::vec2(animal->position().x, animal->position().z));
        radii.push_back(config::kAnimalSeparationRadius);
        homes.push_back(animal->home());
    }
    separatePositions(positions, radii, homes, config::kAnimalWanderRadius);
    for (std::size_t i = 0; i < animals_.size(); i++) {
        animals_[i]->setPositionXZ(positions[i]);
    }
}

Animal* Scene::findInteractionTarget(const glm::vec3& cameraPosition,
                                     const glm::vec3& cameraFront) {
    std::vector<glm::vec2> positions;
    for (const auto& animal : animals_) {
        positions.push_back(glm::vec2(animal->position().x, animal->position().z));
    }
    int index = chooseInteractionTarget(positions, glm::vec2(cameraPosition.x, cameraPosition.z),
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

std::vector<Circle> Scene::collisionCircles() const {
    std::vector<Circle> circles;
    auto addCircles = [&circles](const Entity& entity) {
        std::vector<Circle> entityCircles = entity.collisionCircles();
        circles.insert(circles.end(), entityCircles.begin(), entityCircles.end());
    };
    for (const auto& object : objects_) {
        addCircles(*object);
    }
    for (const auto& animal : animals_) {
        addCircles(*animal);
    }
    return circles;
}

std::shared_ptr<const Model> Scene::getModel(const std::string& relativePath) {
    auto found = models_.find(relativePath);
    if (found != models_.end()) {
        return found->second;
    }
    auto model = std::make_shared<const Model>(projectPath(std::string(config::kAssetsDir) + "/" +
                                                           relativePath));
    models_[relativePath] = model;
    return model;
}

std::shared_ptr<const SkinnedModel> Scene::getSkinnedModel(const std::string& relativePath) {
    auto found = skinnedModels_.find(relativePath);
    if (found != skinnedModels_.end()) {
        return found->second;
    }
    auto model = std::make_shared<const SkinnedModel>(
        projectPath(std::string(config::kAssetsDir) + "/" + relativePath));
    skinnedModels_[relativePath] = model;
    return model;
}
