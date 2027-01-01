#pragma once

#include <string>

namespace orange::audio {

using SoundHandle = unsigned int;

class IAudioEngine {
public:
    virtual ~IAudioEngine() = default;

    virtual bool initialize(std::string& error) = 0;
    virtual SoundHandle loadSound(const std::string& path) = 0;
    virtual void playSound(SoundHandle sound, float volume = 1.0f) = 0;
    virtual void setMasterVolume(float volume) = 0;
    virtual void shutdown() = 0;
};

IAudioEngine* createAudioEngine();
bool probeAudioFile(const std::string& path, float& durationSeconds, std::string& error);

}
