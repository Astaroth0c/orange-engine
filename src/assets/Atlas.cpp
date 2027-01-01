#include "assets/Atlas.hpp"

#include <algorithm>

namespace orange::assets {

AtlasResult packAtlas(const Image& source, const std::vector<SpriteFrame>& frames) {
    AtlasResult result;
    if (frames.empty() || source.width <= 0 || source.height <= 0) return result;

    std::vector<SpriteFrame> sorted = frames;
    std::sort(sorted.begin(), sorted.end(), [](const SpriteFrame& a, const SpriteFrame& b) {
        return a.h > b.h;
    });

    long area = 0;
    int maxWidth = 1;
    int maxHeight = 1;
    for (const SpriteFrame& f : sorted) {
        area += (long)f.w * f.h;
        if (f.w > maxWidth) maxWidth = f.w;
        if (f.h > maxHeight) maxHeight = f.h;
    }

    int atlasWidth = 64;
    while ((long)atlasWidth * atlasWidth < area || atlasWidth < maxWidth) atlasWidth *= 2;

    for (int attempt = 0; attempt < 12; ++attempt) {
        const int atlasHeight = maxHeight << attempt;
        int x = 0;
        int y = 0;
        int shelfHeight = 0;
        int usedHeight = 0;
        bool fits = true;
        std::vector<SpriteFrame> placed = sorted;
        for (SpriteFrame& f : placed) {
            if (x + f.w > atlasWidth) {
                x = 0;
                y += shelfHeight;
                shelfHeight = 0;
            }
            if (y + f.h > atlasHeight) {
                fits = false;
                break;
            }
            f.x = x;
            f.y = y;
            x += f.w;
            if (f.h > shelfHeight) shelfHeight = f.h;
            if (f.y + f.h > usedHeight) usedHeight = f.y + f.h;
        }
        if (!fits) continue;

        result.image.width = atlasWidth;
        result.image.height = usedHeight > 0 ? usedHeight : 1;
        result.image.rgba.assign((size_t)result.image.width * result.image.height * 4, 0);
        result.frames = placed;

        for (const SpriteFrame& f : placed) {
            for (int row = 0; row < f.h; ++row) {
                for (int col = 0; col < f.w; ++col) {
                    const int src = ((f.srcY + row) * source.width + (f.srcX + col)) * 4;
                    const int dst = ((f.y + row) * result.image.width + (f.x + col)) * 4;
                    for (int c = 0; c < 4; ++c) result.image.rgba[dst + c] = source.rgba[src + c];
                }
            }
        }
        return result;
    }
    return result;
}

}
