#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "core/Log.hpp"
#include "render/RenderBackend.hpp"
#include "ui/UI.hpp"

#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

std::vector<std::string> gDroppedFiles;

void dropCallback(GLFWwindow*, int count, const char** paths) {
    gDroppedFiles.assign(paths, paths + count);
}

bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

std::string findFont(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::strncmp(argv[i], "--font=", 7) == 0) return argv[i] + 7;
    }
    const char* candidates[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/dejavu/DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf",
    };
    for (const char* candidate : candidates) {
        if (fileExists(candidate)) return candidate;
    }
    return "";
}

void buildDemoUI(orange::ui::UI& ui) {
    ui.panel("demo", "Orange Engine UI", 40.0f, 40.0f, 340.0f, 280.0f);
    ui.text(56.0f, 76.0f, "Fase 2 - UI custom", 0.8f);
    if (ui.button("btn", "Clique aqui", 56.0f, 116.0f, 160.0f, 40.0f)) {
        orange::log(orange::LogLevel::Info, "UI button clicked");
    }
    const std::vector<std::string>& files = ui.droppedFiles();
    ui.text(56.0f, 176.0f, "Arquivos arrastados: " + std::to_string(files.size()), 0.7f);
    for (size_t i = 0; i < files.size() && i < 3; ++i) {
        ui.text(56.0f, 204.0f + (float)i * 20.0f, files[i], 0.5f);
    }
}

}

int main(int argc, char** argv) {
    const bool smokeTest = argc > 1 && std::strcmp(argv[1], "--smoke-test") == 0;

    orange::log(orange::LogLevel::Info, "Orange Engine 0.3.0 (Fase 2)");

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
    glfwSetDropCallback(window, dropCallback);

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

    int exitCode = 0;
    {
        orange::ui::UI ui(backend);
        const std::string fontPath = findFont(argc, argv);
        if (!fontPath.empty() && ui.loadFont(fontPath)) {
            orange::log(orange::LogLevel::Info, "Font loaded: " + fontPath);
        } else {
            orange::log(orange::LogLevel::Warning, "Font not found; text disabled");
        }

        auto renderFrame = [&](const orange::ui::MouseState& mouse) {
            backend->beginFrame({});
            backend->drawSmokeTriangle();
            int width = 0;
            int height = 0;
            glfwGetFramebufferSize(window, &width, &height);
            ui.setDroppedFiles(gDroppedFiles);
            ui.beginFrame(width, height, mouse);
            buildDemoUI(ui);
            backend->endFrame(window);
        };

        if (smokeTest) {
            renderFrame({});
            const bool ok = !backend->hasError();
            orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                        ok ? "SMOKE TEST OK" : "SMOKE TEST FAILED");
            exitCode = ok ? 0 : 1;
        } else {
            orange::ui::MouseState mouse;
            bool prevLeft = false;
            while (glfwWindowShouldClose(window) == GLFW_FALSE) {
                glfwPollEvents();
                double mx = 0.0;
                double my = 0.0;
                glfwGetCursorPos(window, &mx, &my);
                const bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
                mouse.x = (float)mx;
                mouse.y = (float)my;
                mouse.leftDown = left;
                mouse.leftPressed = left && !prevLeft;
                mouse.leftReleased = !left && prevLeft;
                prevLeft = left;
                renderFrame(mouse);
            }
        }
    }

    delete backend;
    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
