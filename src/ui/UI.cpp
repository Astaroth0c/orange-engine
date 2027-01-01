#include "ui/UI.hpp"

namespace orange::ui {

namespace {
const orange::render::Color panelColor{0.13f, 0.14f, 0.17f, 1.0f};
const orange::render::Color titleColor{0.20f, 0.22f, 0.28f, 1.0f};
const orange::render::Color buttonColor{0.90f, 0.45f, 0.10f, 1.0f};
const orange::render::Color buttonHoverColor{1.0f, 0.55f, 0.15f, 1.0f};
const float titleBarHeight = 24.0f;
const float dockEdge = 24.0f;
}

UI::~UI() {
    font_.unload();
}

void UI::beginFrame(int width, int height, const MouseState& mouse) {
    width_ = width > 0 ? width : 1;
    height_ = height > 0 ? height : 1;
    mouse_ = mouse;
    backend_->beginOverlay(width_, height_);
}

void UI::rectangle(float x, float y, float w, float h, const orange::render::Color& color) {
    backend_->drawRect(x, y, w, h, color);
}

void UI::text(float x, float y, const std::string& content, float scale) {
    if (!font_.loaded()) return;
    float penX = x;
    for (char c : content) {
        const Glyph* g = font_.glyph(c);
        if (g == nullptr) continue;
        if (g->w > 0.0f && g->h > 0.0f) {
            backend_->drawTexturedRect(font_.atlasTexture(),
                                       penX + g->xoff * scale, y + g->yoff * scale,
                                       g->w * scale, g->h * scale,
                                       g->u0, g->v0, g->u1, g->v1);
        }
        penX += g->advance * scale;
    }
}

bool UI::button(const char* id, const char* label, float x, float y, float w, float h) {
    const Rect r{x, y, w, h};
    const bool hover = contains(r, mouse_.x, mouse_.y);
    if (hover && mouse_.leftPressed) activeId_ = id;
    bool clicked = false;
    if (mouse_.leftReleased && activeId_ == id) {
        clicked = hover;
        activeId_.clear();
    }
    rectangle(x, y, w, h, hover ? buttonHoverColor : buttonColor);
    text(x + 10.0f, y + (h - 24.0f) / 2.0f, label);
    return clicked;
}

void UI::panel(const char* id, const char* title, float x, float y, float w, float h) {
    PanelState& state = panels_[id];
    if (!state.initialized) {
        state.rect = Rect{x, y, w, h};
        state.initialized = true;
    }
    Rect& r = state.rect;
    const Rect titleBar{r.x, r.y, r.w, titleBarHeight};

    if (mouse_.leftPressed && contains(titleBar, mouse_.x, mouse_.y)) {
        activeId_ = id;
        dragOffsetX_ = mouse_.x - r.x;
        dragOffsetY_ = mouse_.y - r.y;
    }
    if (activeId_ == id && mouse_.leftDown) {
        r.x = mouse_.x - dragOffsetX_;
        r.y = mouse_.y - dragOffsetY_;
    }
    if (activeId_ == id && mouse_.leftReleased) {
        activeId_.clear();
        if (mouse_.x <= dockEdge) {
            r = Rect{0.0f, 0.0f, width_ / 2.0f, (float)height_};
        } else if (mouse_.x >= (float)width_ - dockEdge) {
            r = Rect{width_ / 2.0f, 0.0f, width_ / 2.0f, (float)height_};
        } else if (mouse_.y <= dockEdge) {
            r = Rect{0.0f, 0.0f, (float)width_, height_ / 2.0f};
        } else if (mouse_.y >= (float)height_ - dockEdge) {
            r = Rect{0.0f, height_ / 2.0f, (float)width_, height_ / 2.0f};
        }
    }

    rectangle(r.x, r.y, r.w, r.h, panelColor);
    rectangle(r.x, r.y, r.w, titleBarHeight, titleColor);
    text(r.x + 8.0f, r.y + 2.0f, title, 0.6f);
}

}
