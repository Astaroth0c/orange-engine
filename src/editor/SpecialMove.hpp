#pragma once

#include <string>

namespace orange::editor {

struct SpecialMove {
    std::string animation;
    float triggerTime = 0.0f;
    std::string backgroundClip;
    float freezeDuration = 1.0f;
};

}
