#pragma once

#include "render/RenderBackend.hpp"
#include "ui/Font.hpp"

#include <map>
#include <string>
#include <vector>

namespace orange::ui {

struct MouseState {
    float x = 0.0f;
    float y = 0.0f;
    bool leftDown = false;
    bool leftPressed = false;
    bool leftReleased = false;
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
};

inline bool contains(const Rect& r, float x, float y) {
    return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

class UI {
public:
    explicit UI(orange::render::IRenderBackend* backend) : backend_(backend) {}
    ~UI();

    bool loadFont(const std::string& path) { return font_.load(backend_, path); }

    void beginFrame(int width, int height, const MouseState& mouse);
    void setDroppedFiles(std::vector<std::string> paths) { droppedFiles_ = std::move(paths); }
    const std::vector<std::string>& droppedFiles() const { return droppedFiles_; }

    void rectangle(float x, float y, float w, float h, const orange::render::Color& color);
    void text(float x, float y, const std::string& content, float scale = 1.0f);
    bool button(const char* id, const char* label, float x, float y, float w, float h);
    void panel(const char* id, const char* title, float x, float y, float w, float h);

private:
    struct PanelState {
        Rect rect;
        bool initialized = false;
    };

    orange::render::IRenderBackend* backend_;
    Font font_;
    MouseState mouse_;
    int width_ = 1;
    int height_ = 1;
    std::map<std::string, PanelState> panels_;
    std::string activeId_;
    float dragOffsetX_ = 0.0f;
    float dragOffsetY_ = 0.0f;
    std::vector<std::string> droppedFiles_;
};

}
