#include "assets/Sprite.hpp"

namespace orange::assets {

std::vector<SpriteFrame> sliceGrid(const Image& image, int cols, int rows) {
    std::vector<SpriteFrame> frames;
    if (cols <= 0 || rows <= 0 || image.width <= 0 || image.height <= 0) return frames;
    const int frameWidth = image.width / cols;
    const int frameHeight = image.height / rows;
    if (frameWidth <= 0 || frameHeight <= 0) return frames;
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            const int x = col * frameWidth;
            const int y = row * frameHeight;
            frames.push_back(SpriteFrame{x, y, frameWidth, frameHeight, x, y, 0.5f, 0.5f});
        }
    }
    return frames;
}

SpriteFrame trimFrame(const Image& image, const SpriteFrame& frame) {
    int minX = frame.srcX;
    int minY = frame.srcY;
    int maxX = frame.srcX + frame.w;
    int maxY = frame.srcY + frame.h;
    bool found = false;
    for (int y = frame.srcY; y < frame.srcY + frame.h; ++y) {
        for (int x = frame.srcX; x < frame.srcX + frame.w; ++x) {
            const int alpha = (y * image.width + x) * 4 + 3;
            if (image.rgba[alpha] > 0) {
                if (!found) {
                    minX = x;
                    minY = y;
                    maxX = x + 1;
                    maxY = y + 1;
                    found = true;
                } else {
                    if (x < minX) minX = x;
                    if (y < minY) minY = y;
                    if (x + 1 > maxX) maxX = x + 1;
                    if (y + 1 > maxY) maxY = y + 1;
                }
            }
        }
    }
    if (!found) return frame;
    SpriteFrame result = frame;
    result.x += minX - frame.srcX;
    result.y += minY - frame.srcY;
    result.srcX = minX;
    result.srcY = minY;
    result.w = maxX - minX;
    result.h = maxY - minY;
    return result;
}

}
