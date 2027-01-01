#pragma once

#include <string>
#include <vector>

namespace orange::animation {

struct AnimFrame {
    std::string asset;
    int srcX = 0;
    int srcY = 0;
    int srcW = 0;
    int srcH = 0;
    float duration = 0.1f;
};

struct AnimationClip {
    std::string name;
    bool loop = true;
    std::vector<AnimFrame> frames;
};

int sampleClip(const AnimationClip& clip, float time);
float clipDuration(const AnimationClip& clip);

}
