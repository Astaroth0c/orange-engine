#include "ui/Font.hpp"

#include <fstream>
#include <iterator>

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

namespace orange::ui {

namespace {
constexpr int atlasSize = 512;
constexpr int firstChar = 32;
constexpr int charCount = 96;
constexpr float pixelHeight = 24.0f;
}

bool Font::load(orange::render::IRenderBackend* backend, const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)),
                                    std::istreambuf_iterator<char>());
    if (data.empty()) return false;

    std::vector<unsigned char> bitmap(atlasSize * atlasSize, 0);
    std::vector<stbtt_bakedchar> charData(charCount);
    const int result = stbtt_BakeFontBitmap(data.data(), 0, pixelHeight,
                                            bitmap.data(), atlasSize, atlasSize,
                                            firstChar, charCount, charData.data());
    if (result <= 0) return false;

    std::vector<unsigned char> rgba(atlasSize * atlasSize * 4);
    for (int i = 0; i < atlasSize * atlasSize; ++i) {
        rgba[i * 4 + 0] = 255;
        rgba[i * 4 + 1] = 255;
        rgba[i * 4 + 2] = 255;
        rgba[i * 4 + 3] = bitmap[i];
    }

    backend_ = backend;
    atlasTexture_ = backend_->createTexture(atlasSize, atlasSize, rgba.data());
    if (atlasTexture_ == 0) {
        backend_ = nullptr;
        return false;
    }

    glyphs_.resize(charCount);
    for (int i = 0; i < charCount; ++i) {
        Glyph& g = glyphs_[i];
        g.u0 = (float)charData[i].x0 / (float)atlasSize;
        g.v0 = (float)charData[i].y0 / (float)atlasSize;
        g.u1 = (float)charData[i].x1 / (float)atlasSize;
        g.v1 = (float)charData[i].y1 / (float)atlasSize;
        g.xoff = (float)charData[i].xoff;
        g.yoff = (float)charData[i].yoff;
        g.w = (float)(charData[i].x1 - charData[i].x0);
        g.h = (float)(charData[i].y1 - charData[i].y0);
        g.advance = (float)charData[i].xadvance;
    }
    hasGlyphs_ = true;
    return true;
}

void Font::unload() {
    if (backend_ != nullptr && atlasTexture_ != 0) {
        backend_->destroyTexture(atlasTexture_);
    }
    backend_ = nullptr;
    atlasTexture_ = 0;
    hasGlyphs_ = false;
    glyphs_.clear();
}

const Glyph* Font::glyph(char c) const {
    if (!hasGlyphs_) return nullptr;
    const int index = c - firstChar;
    if (index < 0 || index >= (int)glyphs_.size()) return nullptr;
    return &glyphs_[index];
}

}
