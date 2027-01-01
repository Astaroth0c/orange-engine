#pragma once

#include <string>

struct GLFWwindow;

namespace orange::render {

using TextureHandle = unsigned int;

struct ClearColor {
    float r = 0.08f;
    float g = 0.09f;
    float b = 0.12f;
    float a = 1.0f;
};

struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    virtual const char* name() const = 0;
    virtual bool initialize(GLFWwindow* window, std::string& error) = 0;
    virtual void beginFrame(const ClearColor& color) = 0;
    virtual void drawSmokeTriangle() = 0;
    virtual void beginOverlay(int width, int height) = 0;
    virtual void drawRect(float x, float y, float w, float h, const Color& color) = 0;
    virtual TextureHandle createTexture(int width, int height, const unsigned char* rgbaPixels) = 0;
    virtual void destroyTexture(TextureHandle texture) = 0;
    virtual void drawTexturedRect(TextureHandle texture, float x, float y, float w, float h,
                                  float u0, float v0, float u1, float v1) = 0;
    virtual void drawTexturedRectRotated(TextureHandle texture, float cx, float cy, float w, float h,
                                         float rotationDeg, float u0, float v0, float u1, float v1) = 0;
    virtual void endFrame(GLFWwindow* window) = 0;
    virtual bool hasError() const = 0;
};

IRenderBackend* createOpenGLBackend();

}
