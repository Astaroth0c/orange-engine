#pragma once

#include <string>

struct GLFWwindow;

namespace orange::render {

struct ClearColor {
    float r = 0.08f;
    float g = 0.09f;
    float b = 0.12f;
    float a = 1.0f;
};

class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    virtual const char* name() const = 0;
    virtual bool initialize(GLFWwindow* window, std::string& error) = 0;
    virtual void beginFrame(const ClearColor& color) = 0;
    virtual void drawSmokeTriangle() = 0;
    virtual void endFrame(GLFWwindow* window) = 0;
    virtual bool hasError() const = 0;
};

IRenderBackend* createOpenGLBackend();

}
