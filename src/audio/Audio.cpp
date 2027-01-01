#include "audio/Audio.hpp"

#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

#include <vector>

namespace orange::audio {

namespace {

class MiniaudioEngine final : public IAudioEngine {
public:
    ~MiniaudioEngine() override { shutdown(); }

    bool initialize(std::string& error) override {
        if (ma_engine_init(nullptr, &engine_) != MA_SUCCESS) {
            error = "falha ao inicializar o device de audio";
            ready_ = false;
            return false;
        }
        ready_ = true;
        return true;
    }

    SoundHandle loadSound(const std::string& path) override {
        if (!ready_) return 0;
        ma_sound* sound = new ma_sound{};
        if (ma_sound_init_from_file(&engine_, path.c_str(), 0, nullptr, nullptr, sound) != MA_SUCCESS) {
            delete sound;
            return 0;
        }
        sounds_.push_back(sound);
        return (SoundHandle)sounds_.size();
    }

    void playSound(SoundHandle sound, float volume) override {
        if (!ready_ || sound == 0 || sound > sounds_.size()) return;
        ma_sound* s = sounds_[sound - 1];
        ma_sound_stop(s);
        ma_sound_seek_to_pcm_frame(s, 0);
        ma_sound_set_volume(s, volume);
        ma_sound_start(s);
    }

    void setMasterVolume(float volume) override {
        if (ready_) ma_engine_set_volume(&engine_, volume);
    }

    void shutdown() override {
        for (ma_sound* sound : sounds_) {
            ma_sound_uninit(sound);
            delete sound;
        }
        sounds_.clear();
        if (ready_) {
            ma_engine_uninit(&engine_);
            ready_ = false;
        }
    }

private:
    ma_engine engine_{};
    std::vector<ma_sound*> sounds_;
    bool ready_ = false;
};

}

IAudioEngine* createAudioEngine() {
    return new MiniaudioEngine();
}

bool probeAudioFile(const std::string& path, float& durationSeconds, std::string& error) {
    ma_decoder decoder;
    if (ma_decoder_init_file(path.c_str(), nullptr, &decoder) != MA_SUCCESS) {
        error = "falha ao decodificar: " + path;
        return false;
    }
    ma_uint64 frameCount = 0;
    if (ma_decoder_get_length_in_pcm_frames(&decoder, &frameCount) != MA_SUCCESS || frameCount == 0) {
        ma_decoder_uninit(&decoder);
        error = "arquivo de audio vazio ou invalido: " + path;
        return false;
    }
    durationSeconds = (float)frameCount / (float)decoder.outputSampleRate;
    ma_decoder_uninit(&decoder);
    return true;
}

}
