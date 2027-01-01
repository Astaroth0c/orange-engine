#pragma once

#include "assets/Image.hpp"

#include <vector>

namespace orange::assets {

struct SpriteFrame {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    int srcX = 0;
    int srcY = 0;
    float pivotX = 0.5f;
    float pivotY = 0.5f;
};

std::vector<SpriteFrame> sliceGrid(const Image& image, int cols, int rows);
SpriteFrame trimFrame(const Image& image, const SpriteFrame& frame);

}
