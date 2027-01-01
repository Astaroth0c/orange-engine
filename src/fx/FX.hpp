#pragma once

#include <string>

namespace orange::fx {

struct SuperBackgroundConfig {
    std::string clip;
    float freezeDuration = 1.0f;
    bool enabled = true;
};

class SuperBackgroundSystem {
public:
    void configure(const SuperBackgroundConfig& config);
    void setClip(const std::string& clip);
    void setFreezeDuration(float duration);
    void setEnabled(bool enabled);

    void trigger();
    void triggerEnd();
    void update(float dt);

    bool backgroundActive() const { return backgroundActive_; }
    bool freezeActive() const { return freezeActive_; }
    float backgroundTime() const { return backgroundTime_; }
    const std::string& clipName() const { return clipName_; }
    float freezeDuration() const { return freezeDuration_; }
    bool enabled() const { return enabled_; }

private:
    std::string clipName_;
    float freezeDuration_ = 1.0f;
    bool enabled_ = true;
    bool configured_ = false;
    bool backgroundActive_ = false;
    bool freezeActive_ = false;
    float freezeTime_ = 0.0f;
    float backgroundTime_ = 0.0f;
};

}
