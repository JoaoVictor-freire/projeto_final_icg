#pragma once

#include <glm/vec3.hpp>

// Constantes do projeto, reunidas aqui para ficarem fáceis de ajustar.
namespace config {

// Janela
constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr const char* kWindowTitle = "Fazenda 3D";

// Cor de fundo (azul-céu) em RGB, de 0 a 1
inline const glm::vec3 kSkyColor(0.53f, 0.81f, 0.92f);

// Maior deltaTime aceito, em segundos. Evita saltos grandes quando o programa
// trava por um instante (por exemplo, ao arrastar a janela).
constexpr float kMaxDeltaTime = 0.1f;

// Movimento
constexpr float kMoveSpeed = 5.0f;      // unidades por segundo
constexpr float kRunMultiplier = 2.0f;  // Shift multiplica a velocidade por este valor

// Câmera
constexpr float kEyeHeight = 1.7f;         // altura fixa dos olhos
constexpr float kMouseSensitivity = 0.1f;  // graus girados por pixel de mouse
constexpr float kMaxPitch = 89.0f;         // limite para olhar para cima e para baixo, em graus
constexpr float kFieldOfView = 60.0f;      // abertura vertical da câmera, em graus
constexpr float kNearPlane = 0.1f;         // nada mais perto que isso é desenhado
constexpr float kFarPlane = 300.0f;        // nada mais longe que isso é desenhado
inline const glm::vec3 kCameraStart(0.0f, kEyeHeight, 0.0f);
constexpr float kCameraStartYaw = -90.0f;  // -90° = olhando para -Z

// Colisão (no plano XZ)
constexpr float kCameraRadius = 0.3f;        // "largura" da câmera: distância mínima dos objetos
constexpr float kStepOverHeight = 0.7f;      // objetos mais baixos que isso não bloqueiam a passagem
constexpr float kMinCollisionRadius = 0.25f;  // raio mínimo dos círculos (cercas são muito finas)
constexpr float kCollisionStep = 0.1f;        // maior passo da câmera entre duas checagens

// Interação com os animais
constexpr float kInteractionDistance = 3.0f;  // distância máxima até o animal
constexpr float kInteractionAngle = 30.0f;    // ângulo máximo entre a mira e o animal, em graus
// Pulos feitos em código, só para animais sem o clipe Jump (modelo animado
// que não carregou); com o clipe, a reação dura uma vez a animação.
constexpr float kReactionDuration = 1.0f;     // duração da reação (pulos), em segundos
constexpr float kReactionHops = 2.0f;         // quantos pulos cabem na reação
constexpr float kJumpHeight = 0.4f;           // altura de cada pulo
constexpr float kAnimalTurnSpeed = 360.0f;    // graus por segundo ao virar para a câmera
constexpr const char* kSoundsDir = "assets/sounds";  // som de cada animal: <tipo>.wav

// Passeio dos animais (etapa 8)
constexpr float kAnimalWanderRadius = 3.0f;      // raio do círculo de passeio em torno da posição inicial
constexpr float kAnimalWalkSpeed = 1.0f;         // unidades por segundo ao passear
constexpr float kAnimalIdleMinSeconds = 2.0f;    // menor pausa parado antes de escolher novo destino
constexpr float kAnimalIdleMaxSeconds = 5.0f;    // maior pausa parado
constexpr float kAnimalArrivalDistance = 0.15f;  // distância para considerar que chegou ao destino

// Terreno
constexpr float kTerrainSize = 100.0f;      // lado do terreno quadrado, em unidades
constexpr float kGroundTextureTile = 4.0f;  // a textura do chão se repete a cada 4 unidades
constexpr const char* kGroundTexture = "assets/textures/ground.jpg";
// Cores do xadrez desenhado quando a textura do chão não existe
inline const glm::vec3 kGroundFallbackColorA(0.36f, 0.62f, 0.25f);
inline const glm::vec3 kGroundFallbackColorB(0.30f, 0.53f, 0.21f);

// Modelos
inline const glm::vec3 kMissingModelColor(1.0f, 0.0f, 1.0f);  // magenta: cubo de modelo faltando

// Iluminação (Blinn-Phong). Cores em valores lineares (antes da correção de gama).
inline const glm::vec3 kSunDirection(0.45f, 0.75f, 0.5f);  // aponta para o sol (alto, à direita)
inline const glm::vec3 kSunColor(1.0f, 0.95f, 0.85f);      // branco levemente amarelado
inline const glm::vec3 kSkyAmbient(0.32f, 0.36f, 0.42f);   // luz ambiente vinda do céu (azulada)
inline const glm::vec3 kGroundAmbient(0.16f, 0.15f, 0.12f);  // luz ambiente refletida pelo chão
constexpr float kSpecularStrength = 0.15f;  // brilho fraco: os modelos são foscos
constexpr float kShininess = 32.0f;

// Cena e céu
constexpr const char* kAssetsDir = "assets";  // os modelos do scene.txt são relativos a esta pasta
constexpr const char* kSceneFile = "assets/scene.txt";
constexpr const char* kSkyTexture = "assets/textures/sky.hdr";  // foto panorâmica 360°

}  // namespace config
