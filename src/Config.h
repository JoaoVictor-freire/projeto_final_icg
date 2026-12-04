#pragma once

// Constantes do projeto, reunidas aqui para ficarem fáceis de ajustar.
// As próximas etapas acrescentam velocidade, altura da câmera, raios etc.
namespace config {

// Janela
constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;
constexpr const char* kWindowTitle = "Fazenda 3D";

// Cor de fundo (azul-céu) em RGB, de 0 a 1
constexpr float kSkyColor[3] = {0.53f, 0.81f, 0.92f};

// Maior deltaTime aceito, em segundos. Evita saltos grandes quando o programa
// trava por um instante (por exemplo, ao arrastar a janela).
constexpr float kMaxDeltaTime = 0.1f;

}  // namespace config
