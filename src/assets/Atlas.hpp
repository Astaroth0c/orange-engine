#pragma once

#include "assets/Sprite.hpp"

#include <vector>

namespace orange::assets {

struct AtlasResult {
    Image image;
    std::vector<SpriteFrame> frames;
};

AtlasResult packAtlas(const Image& source, const std::vector<SpriteFrame>& frames);

}
