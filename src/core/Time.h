#pragma once

// Mede o tempo entre um quadro e outro (deltaTime). Multiplicar velocidades
// por deltaTime faz o movimento ser igual em computadores rápidos e lentos.
class Time {
public:
    Time();

    // Chamar uma vez por quadro, antes de atualizar a cena.
    void update();

    // Segundos desde o quadro anterior (limitado a config::kMaxDeltaTime).
    float deltaTime() const { return deltaTime_; }

    // Quadros por segundo, recalculado a cada 1 segundo.
    int fps() const { return fps_; }

    // true no quadro em que o valor de fps() acabou de mudar.
    bool fpsUpdated() const { return fpsUpdated_; }

private:
    double lastTime_;
    float deltaTime_ = 0.0f;

    // Contagem de quadros para calcular o FPS
    double fpsTimer_ = 0.0;
    int frameCount_ = 0;
    int fps_ = 0;
    bool fpsUpdated_ = false;
};
