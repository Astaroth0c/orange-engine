#include "animation/Animation.hpp"

#include <cmath>

namespace orange::animation {

float clipDuration(const AnimationClip& clip) {
    float total = 0.0f;
    for (const AnimFrame& f : clip.frames) total += f.duration;
    return total;
}

int sampleClip(const AnimationClip& clip, float time) {
    if (clip.frames.empty()) return -1;
    const float total = clipDuration(clip);
    if (total <= 0.0f) return 0;
    if (clip.loop) {
        time = std::fmod(time, total);
        if (time < 0.0f) time += total;
    } else if (time >= total) {
        return (int)clip.frames.size() - 1;
    }
    float acc = 0.0f;
    for (size_t i = 0; i < clip.frames.size(); ++i) {
        acc += clip.frames[i].duration;
        if (time < acc) return (int)i;
    }
    return (int)clip.frames.size() - 1;
}

}
