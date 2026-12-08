#include "scene/Scene.h"

#include <glad/gl.h>
#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <utility>

#include "Config.h"
#include "core/Paths.h"
#include "render/Model.h"
#include "render/Shader.h"
#include "render/SkinnedModel.h"
#include "scene/BuildingCollision.h"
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

Scene::InstancedBatch::InstancedBatch(std::shared_ptr<const Model> model,
                                      unsigned int instanceVbo, int instanceCount)
    : model(std::move(model)), instanceVbo(instanceVbo), instanceCount(instanceCount) {}

Scene::InstancedBatch::~InstancedBatch() {
    if (instanceVbo != 0) {
        glDeleteBuffers(1, &instanceVbo);
    }
}

Scene::InstancedBatch::InstancedBatch(InstancedBatch&& other) noexcept
    : model(std::move(other.model)),
      instanceVbo(other.instanceVbo),
      instanceCount(other.instanceCount) {
    other.instanceVbo = 0;
    other.instanceCount = 0;
}

Scene::InstancedBatch& Scene::InstancedBatch::operator=(InstancedBatch&& other) noexcept {
    if (this != &other) {
        if (instanceVbo != 0) {
            glDeleteBuffers(1, &instanceVbo);
        }
        model = std::move(other.model);
        instanceVbo = other.instanceVbo;
        instanceCount = other.instanceCount;
        other.instanceVbo = 0;
        other.instanceCount = 0;
    }
    return *this;
}

bool Scene::load(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        std::fprintf(stderr, "Aviso: arquivo da cena %s não encontrado; a fazenda ficará vazia.\n",
                     path.c_str());
        return false;
    }

    objects_.clear();
    instancedBatches_.clear();
    doors_.clear();
    animals_.clear();
    pointLightPositions_.clear();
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
            auto entity = std::make_unique<Entity>(getModel(modelPath), position, rotationY, scale);
            // Construções com interior acessível trocam a caixa cheia por paredes ocas.
            std::vector<LocalBoxXZ> wallBoxes = openBuildingCollisionBoxes(modelPath);
            if (!wallBoxes.empty()) {
                entity->setLocalCollisionBoxes(wallBoxes, config::kWallCollisionRadius);
            }
            if (pathEndsWith(modelPath, "Lantern.obj") &&
                static_cast<int>(pointLightPositions_.size()) < config::kMaxPointLights) {
                pointLightPositions_.push_back(
                    position + glm::vec3(0.0f, config::kLanternLightOffsetY * scale, 0.0f));
            }
            objects_.push_back(std::move(entity));
        } else if (type == "porta") {
            float openDeltaYaw = config::kDoorOpenAngle;
            fields >> openDeltaYaw;  // opcional; se omitido, usa kDoorOpenAngle
            doors_.push_back(std::make_unique<Door>(getModel(modelPath),
                                                    projectPath(config::kDoorSound), position,
                                                    rotationY, scale, openDeltaYaw));
        } else {
            // Qualquer outro tipo é um animal; o tipo é o nome dele e também
            // escolhe o som (assets/sounds/<tipo>.wav).
            std::string soundPath =
                projectPath(std::string(config::kSoundsDir) + "/" + type + ".wav");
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
    std::size_t maxDynamicCircles = doors_.size() * 6 + animals_.size() * 2;
    collisionCirclesBuffer_.reserve(staticCollisionCircles_.size() + maxDynamicCircles);
    animalObstacleBuffer_.reserve(staticCollisionCircles_.size() + doors_.size() * 6);
    interactionPositionsBuffer_.reserve(animals_.size() + doors_.size());
    animalPositionsBuffer_.reserve(animals_.size());
    animalRadiiBuffer_.assign(animals_.size(), config::kAnimalSeparationRadius);
    animalHomesBuffer_.clear();
    animalHomesBuffer_.reserve(animals_.size());
    for (const auto& animal : animals_) {
        animalHomesBuffer_.push_back(animal->home());
    }

    // Agrupa os objetos estáticos por modelo compartilhado e envia as matrizes
    // de cada lote uma única vez para a GPU (GL_STATIC_DRAW).
    struct BatchBuild {
        std::shared_ptr<const Model> model;
        std::vector<glm::mat4> matrices;
    };
    std::vector<BatchBuild> grouped;
    std::unordered_map<const Model*, std::size_t> batchByModel;
    for (const auto& object : objects_) {
        const std::shared_ptr<const Model>& model = object->model();
        if (!model) {
            continue;
        }
        auto [it, inserted] = batchByModel.emplace(model.get(), grouped.size());
        if (inserted) {
            grouped.push_back({model, {}});
        }
        grouped[it->second].matrices.push_back(object->modelMatrix());
    }
    instancedBatches_.reserve(grouped.size());
    for (auto& group : grouped) {
        unsigned int vbo = 0;
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(group.matrices.size() * sizeof(glm::mat4)),
                     group.matrices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        instancedBatches_.emplace_back(std::move(group.model), vbo,
                                       static_cast<int>(group.matrices.size()));
    }

    std::printf(
        "Cena carregada: %s (%zu objetos em %zu lotes instanciados, %zu portas, %zu animais, "
        "%zu modelos diferentes)\n",
        path.c_str(), objects_.size(), instancedBatches_.size(), doors_.size(), animals_.size(),
        models_.size() + skinnedModels_.size());
    return true;
}

void Scene::update(float deltaTime) {
    for (const auto& door : doors_) {
        door->update(deltaTime);
    }

    for (const auto& animal : animals_) {
        animal->update(deltaTime);
    }

    // Separação entre animais e bloqueio contra paredes, cercas e portas:
    // nenhum animal atravessa paredes nem entra nas construções.
    animalPositionsBuffer_.clear();
    for (const auto& animal : animals_) {
        animalPositionsBuffer_.push_back(glm::vec2(animal->position().x, animal->position().z));
    }
    separatePositions(animalPositionsBuffer_, animalRadiiBuffer_, animalHomesBuffer_,
                      config::kAnimalWanderRadius);

    fillWorldObstacles(animalObstacleBuffer_);
    for (std::size_t i = 0; i < animals_.size(); i++) {
        glm::vec2 before = animalPositionsBuffer_[i];
        glm::vec2 pushed =
            pushOutOfCircles(before, config::kAnimalSeparationRadius, animalObstacleBuffer_);
        glm::vec2 diff = pushed - before;
        if (glm::dot(diff, diff) > 1e-6f) {
            glm::vec2 fromHome = pushed - animalHomesBuffer_[i];
            float distFromHome = glm::length(fromHome);
            if (distFromHome > config::kAnimalWanderRadius) {
                pushed =
                    animalHomesBuffer_[i] + (fromHome / distFromHome) * config::kAnimalWanderRadius;
            }
            animals_[i]->stopWalkingIfBlocked();
        }
        animals_[i]->setPositionXZ(pushed);
    }
}

InteractionTarget Scene::findInteractionTarget(const glm::vec3& cameraPosition,
                                               const glm::vec3& cameraFront) {
    interactionPositionsBuffer_.clear();
    for (const auto& animal : animals_) {
        interactionPositionsBuffer_.push_back(
            glm::vec2(animal->position().x, animal->position().z));
    }
    for (const auto& door : doors_) {
        interactionPositionsBuffer_.push_back(door->interactionCenterXZ());
    }

    int index = chooseInteractionTarget(interactionPositionsBuffer_,
                                        glm::vec2(cameraPosition.x, cameraPosition.z),
                                        glm::vec2(cameraFront.x, cameraFront.z),
                                        config::kInteractionDistance, config::kInteractionAngle);
    if (index < 0) {
        return {};
    }

    std::size_t idx = static_cast<std::size_t>(index);
    if (idx < animals_.size()) {
        Animal* animal = animals_[idx].get();
        std::string prompt;
        if (animal->state() != AnimalState::Reacting) {
            prompt = "E: interagir com " + animal->name();
        }
        return {animal, nullptr, std::move(prompt)};
    }

    Door* door = doors_[idx - animals_.size()].get();
    std::string prompt = door->isOpen() ? "E: fechar porta" : "E: abrir porta";
    return {nullptr, door, std::move(prompt)};
}

void Scene::draw(const Shader& staticShader, const Shader& instancedShader,
                 const Shader& skinnedShader) const {
    // Agrupa por shader para minimizar trocas de programa e chamadas de desenho.
    instancedShader.use();
    for (const InstancedBatch& batch : instancedBatches_) {
        batch.model->drawInstanced(instancedShader, batch.instanceVbo, batch.instanceCount);
    }

    // Portas articuladas e eventuais animais estáticos usam uModel por quadro (basic.vert).
    bool staticShaderBound = false;
    for (const auto& door : doors_) {
        if (!staticShaderBound) {
            staticShader.use();
            staticShaderBound = true;
        }
        door->draw(staticShader);
    }
    for (const auto& animal : animals_) {
        if (!animal->isAnimated()) {
            if (!staticShaderBound) {
                staticShader.use();
                staticShaderBound = true;
            }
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

void Scene::drawShadow(const Shader& staticShadowShader, const Shader& instancedShadowShader,
                       const Shader& skinnedShadowShader) const {
    instancedShadowShader.use();
    for (const InstancedBatch& batch : instancedBatches_) {
        batch.model->drawGeometryInstanced(batch.instanceVbo, batch.instanceCount);
    }

    bool staticShaderBound = false;
    for (const auto& door : doors_) {
        if (!staticShaderBound) {
            staticShadowShader.use();
            staticShaderBound = true;
        }
        door->drawDepth(staticShadowShader);
    }
    for (const auto& animal : animals_) {
        if (!animal->isAnimated()) {
            if (!staticShaderBound) {
                staticShadowShader.use();
                staticShaderBound = true;
            }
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

void Scene::fillWorldObstacles(std::vector<Circle>& out) const {
    out = staticCollisionCircles_;
    for (const auto& door : doors_) {
        if (door->blocksPassage()) {
            std::vector<Circle> doorCircles = door->collisionCircles();
            out.insert(out.end(), doorCircles.begin(), doorCircles.end());
        }
    }
}

const std::vector<Circle>& Scene::collisionCircles() const {
    fillWorldObstacles(collisionCirclesBuffer_);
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
