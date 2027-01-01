#include "fx/FX.hpp"

namespace orange::fx {

void SuperBackgroundSystem::configure(const SuperBackgroundConfig& config) {
    clipName_ = config.clip;
    freezeDuration_ = config.freezeDuration;
    enabled_ = config.enabled;
    configured_ = !clipName_.empty();
}

void SuperBackgroundSystem::setClip(const std::string& clip) {
    clipName_ = clip;
    configured_ = !clipName_.empty();
}

void SuperBackgroundSystem::setFreezeDuration(float duration) {
    freezeDuration_ = duration;
}

void SuperBackgroundSystem::setEnabled(bool enabled) {
    enabled_ = enabled;
}

void SuperBackgroundSystem::trigger() {
    if (!enabled_ || !configured_) return;
    backgroundActive_ = true;
    freezeActive_ = true;
    freezeTime_ = 0.0f;
    backgroundTime_ = 0.0f;
}

void SuperBackgroundSystem::triggerEnd() {
    freezeActive_ = false;
    backgroundActive_ = false;
}

void SuperBackgroundSystem::update(float dt) {
    if (freezeActive_) {
        freezeTime_ += dt;
        if (freezeTime_ >= freezeDuration_) {
            freezeActive_ = false;
            backgroundActive_ = false;
        }
    }
    if (backgroundActive_) {
        backgroundTime_ += dt;
    }
}

}
