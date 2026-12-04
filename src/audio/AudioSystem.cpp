#include "audio/AudioSystem.h"

#include <miniaudio.h>

#include <cstdio>

AudioSystem::AudioSystem() : engine_(std::make_unique<ma_engine>()) {
    // O "engine" do miniaudio abre a saída de áudio padrão do sistema e
    // mistura todos os sons que estiverem tocando.
    if (ma_engine_init(nullptr, engine_.get()) != MA_SUCCESS) {
        std::fprintf(stderr, "Aviso: não foi possível iniciar o áudio; o programa segue sem som.\n");
        engine_.reset();
    }
}

AudioSystem::~AudioSystem() {
    // Os sons precisam ser liberados antes do engine que os toca.
    for (auto& entry : sounds_) {
        if (entry.second) {
            ma_sound_uninit(entry.second.get());
        }
    }
    sounds_.clear();
    if (engine_) {
        ma_engine_uninit(engine_.get());
    }
}

bool AudioSystem::load(const std::string& path) {
    auto found = sounds_.find(path);
    if (found != sounds_.end()) {
        return found->second != nullptr;  // já tentou carregar antes
    }
    if (!engine_) {
        return false;
    }

    auto sound = std::make_unique<ma_sound>();
    // DECODE: decodifica o arquivo inteiro agora, para tocar sem atraso depois.
    if (ma_sound_init_from_file(engine_.get(), path.c_str(), MA_SOUND_FLAG_DECODE, nullptr,
                                nullptr, sound.get()) != MA_SUCCESS) {
        std::fprintf(stderr, "Aviso: som %s não encontrado; o animal reage sem som.\n",
                     path.c_str());
        sounds_[path] = nullptr;
        return false;
    }
    sounds_[path] = std::move(sound);
    return true;
}

void AudioSystem::play(const std::string& path) {
    auto found = sounds_.find(path);
    if (found == sounds_.end() || !found->second) {
        return;
    }
    // Volta para o começo (caso ainda esteja tocando) e toca.
    ma_sound_seek_to_pcm_frame(found->second.get(), 0);
    ma_sound_start(found->second.get());
}
