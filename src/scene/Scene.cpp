#include "scene/Scene.h"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "Config.h"
#include "core/Paths.h"
#include "render/Model.h"

bool Scene::load(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "Aviso: arquivo da cena %s não encontrado; a fazenda ficará vazia.\n",
                     path.c_str());
        return false;
    }

    entities_.clear();
    int animalCount = 0;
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

        // Por enquanto animais e objetos são desenhados do mesmo jeito; o
        // comportamento dos animais entra nas etapas 7 e 8.
        if (type != "objeto") {
            animalCount++;
        }
        entities_.push_back(
            std::make_unique<Entity>(getModel(modelPath), glm::vec3(x, y, z), rotationY, scale));
    }

    std::printf("Cena carregada: %s (%zu entidades, %d animais, %zu modelos diferentes)\n",
                path.c_str(), entities_.size(), animalCount, models_.size());
    return true;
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
