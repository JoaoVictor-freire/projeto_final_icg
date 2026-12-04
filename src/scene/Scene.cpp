#include "scene/Scene.h"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "Config.h"
#include "core/Paths.h"
#include "render/Model.h"
#include "scene/Interaction.h"

bool Scene::load(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "Aviso: arquivo da cena %s não encontrado; a fazenda ficará vazia.\n",
                     path.c_str());
        return false;
    }

    entities_.clear();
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
            entities_.push_back(
                std::make_unique<Entity>(getModel(modelPath), position, rotationY, scale));
        } else {
            // Qualquer outro tipo é um animal; o tipo é o nome dele e também
            // escolhe o som (assets/sounds/<tipo>.wav).
            std::string soundPath = projectPath(std::string(config::kSoundsDir) + "/" + type + ".wav");
            auto animal = std::make_unique<Animal>(type, soundPath, getModel(modelPath), position,
                                                   rotationY, scale);
            animals_.push_back(animal.get());
            entities_.push_back(std::move(animal));
        }
    }

    std::printf("Cena carregada: %s (%zu entidades, %zu animais, %zu modelos diferentes)\n",
                path.c_str(), entities_.size(), animals_.size(), models_.size());
    return true;
}

void Scene::update(float deltaTime) {
    for (Animal* animal : animals_) {
        animal->update(deltaTime);
    }
}

Animal* Scene::findInteractionTarget(const glm::vec3& cameraPosition,
                                     const glm::vec3& cameraFront) {
    std::vector<glm::vec2> positions;
    for (const Animal* animal : animals_) {
        positions.push_back(glm::vec2(animal->position().x, animal->position().z));
    }
    int index = chooseInteractionTarget(positions, glm::vec2(cameraPosition.x, cameraPosition.z),
                                        glm::vec2(cameraFront.x, cameraFront.z),
                                        config::kInteractionDistance, config::kInteractionAngle);
    return index >= 0 ? animals_[index] : nullptr;
}

void Scene::draw(const Shader& shader) const {
    for (const auto& entity : entities_) {
        entity->draw(shader);
    }
}

std::vector<Circle> Scene::collisionCircles() const {
    std::vector<Circle> circles;
    for (const auto& entity : entities_) {
        std::vector<Circle> entityCircles = entity->collisionCircles();
        circles.insert(circles.end(), entityCircles.begin(), entityCircles.end());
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
