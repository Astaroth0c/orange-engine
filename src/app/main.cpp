#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "core/Log.hpp"
#include "render/RenderBackend.hpp"

#include <cstring>
#include <string>

int main(int argc, char** argv) {
    const bool smokeTest = argc > 1 && std::strcmp(argv[1], "--smoke-test") == 0;

    orange::log(orange::LogLevel::Info, "Orange Engine 0.2.0 (Fase 1)");

    if (glfwInit() != GLFW_TRUE) {
        orange::log(orange::LogLevel::Error, "Failed to initialize glfw");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    if (smokeTest) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Orange Engine", nullptr, nullptr);
    if (window == nullptr) {
        orange::log(orange::LogLevel::Error, "Failed to create window");
        glfwTerminate();
        return 1;
    }

    orange::render::IRenderBackend* backend = orange::render::createOpenGLBackend();
    std::string error;
    if (!backend->initialize(window, error)) {
        orange::log(orange::LogLevel::Error, "Render initialization failed: " + error);
        delete backend;
        glfwDestroyWindow(window);
        glfwTerminate();
        return 1;
    }
    orange::log(orange::LogLevel::Info, std::string("Render backend: ") + backend->name());

    if (smokeTest) {
        backend->beginFrame({});
        backend->drawSmokeTriangle();
        backend->endFrame(window);
        const bool ok = !backend->hasError();
        orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                    ok ? "SMOKE TEST OK" : "SMOKE TEST FAILED");
        delete backend;
        glfwDestroyWindow(window);
        glfwTerminate();
        return ok ? 0 : 1;
    }

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        backend->beginFrame({});
        backend->drawSmokeTriangle();
        backend->endFrame(window);
        glfwPollEvents();
    }

    delete backend;
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
