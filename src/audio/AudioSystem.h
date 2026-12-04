#pragma once

#include <map>
#include <memory>
#include <string>

// Tipos do miniaudio. Declarados aqui só pelo nome, para não incluir o
// cabeçalho inteiro (que é enorme) em quem usa o AudioSystem.
struct ma_engine;
struct ma_sound;

// Toca sons com o miniaudio. Se o computador não tiver saída de áudio,
// avisa no console e o programa continua, só que sem som.
class AudioSystem {
public:
    AudioSystem();
    ~AudioSystem();

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    // Carrega um som (WAV, MP3 ou FLAC) para tocar depois sem atraso.
    // Retorna false, avisando uma única vez, se o arquivo não abrir.
    bool load(const std::string& path);

    // Toca do começo um som já carregado. Sons não carregados são ignorados.
    void play(const std::string& path);

private:
    std::unique_ptr<ma_engine> engine_;  // vazio se não houver saída de áudio
    // Sons carregados, pelo caminho do arquivo. nullptr marca um arquivo que
    // falhou, para o aviso não se repetir.
    std::map<std::string, std::unique_ptr<ma_sound>> sounds_;
};
