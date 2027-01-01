#pragma once

#include "render/RenderBackend.hpp"

#include <string>
#include <vector>

namespace orange::ui {

struct Glyph {
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    float xoff = 0.0f;
    float yoff = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    float advance = 0.0f;
};

class Font {
public:
    bool load(orange::render::IRenderBackend* backend, const std::string& path);
    void unload();

    bool loaded() const { return atlasTexture_ != 0; }
    orange::render::TextureHandle atlasTexture() const { return atlasTexture_; }
    const Glyph* glyph(char c) const;

private:
    orange::render::IRenderBackend* backend_ = nullptr;
    orange::render::TextureHandle atlasTexture_ = 0;
    std::vector<Glyph> glyphs_;
    bool hasGlyphs_ = false;
};

}
