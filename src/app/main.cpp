#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "assets/Atlas.hpp"
#include "assets/Image.hpp"
#include "assets/Sprite.hpp"
#include "core/Log.hpp"
#include "render/RenderBackend.hpp"
#include "ui/UI.hpp"

#include <cstdio>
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
    ui.text(56.0f, 76.0f, "Fase 3 - Assets", 0.8f);
    if (ui.button("btn", "Clique aqui", 56.0f, 116.0f, 160.0f, 40.0f)) {
        orange::log(orange::LogLevel::Info, "UI button clicked");
    }
    const std::vector<std::string>& files = ui.droppedFiles();
    ui.text(56.0f, 176.0f, "Arquivos arrastados: " + std::to_string(files.size()), 0.7f);
    for (size_t i = 0; i < files.size() && i < 3; ++i) {
        ui.text(56.0f, 204.0f + (float)i * 20.0f, files[i], 0.5f);
    }
}

bool runAssetPipeline(orange::render::IRenderBackend* backend, GLFWwindow* window) {
    using namespace orange::assets;

    Image sheet;
    sheet.width = 64;
    sheet.height = 64;
    sheet.rgba.assign(64 * 64 * 4, 0);
    const unsigned char colors[4][4] = {
        {255, 80, 20, 255}, {20, 200, 80, 255}, {40, 100, 255, 255}, {255, 220, 40, 255},
    };
    for (int q = 0; q < 4; ++q) {
        const int qx = (q % 2) * 32;
        const int qy = (q / 2) * 32;
        for (int y = 4; y < 28; ++y) {
            for (int x = 4; x < 28; ++x) {
                const int dst = ((qy + y) * 64 + (qx + x)) * 4;
                for (int c = 0; c < 4; ++c) sheet.rgba[dst + c] = colors[q][c];
            }
        }
    }

    const std::string tempPath = "smoke_spritesheet.png";
    if (!savePNG(tempPath, sheet)) {
        orange::log(orange::LogLevel::Error, "Asset pipeline: falha ao salvar PNG temporario");
        return false;
    }
    Image loaded;
    std::string error;
    const bool loadOk = loadImage(tempPath, loaded, error);
    std::remove(tempPath.c_str());
    if (!loadOk) {
        orange::log(orange::LogLevel::Error, "Asset pipeline: falha ao importar: " + error);
        return false;
    }

    const std::vector<SpriteFrame> grid = sliceGrid(loaded, 2, 2);
    std::vector<SpriteFrame> trimmed;
    for (const SpriteFrame& f : grid) trimmed.push_back(trimFrame(loaded, f));
    const AtlasResult atlas = packAtlas(loaded, trimmed);
    if (atlas.image.width == 0 || atlas.frames.empty()) {
        orange::log(orange::LogLevel::Error, "Asset pipeline: falha no pack de atlas");
        return false;
    }

    const orange::render::TextureHandle texture =
        backend->createTexture(atlas.image.width, atlas.image.height, atlas.image.rgba.data());

    backend->beginFrame({});
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    backend->beginOverlay(width, height);
    backend->drawTexturedRect(texture, 400.0f, 40.0f,
                              atlas.image.width * 2.0f, atlas.image.height * 2.0f,
                              0.0f, 0.0f, 1.0f, 1.0f);
    backend->endFrame(window);
    backend->destroyTexture(texture);

    orange::log(orange::LogLevel::Info,
                "Asset pipeline OK: " + std::to_string(atlas.frames.size()) + " frames, atlas " +
                std::to_string(atlas.image.width) + "x" + std::to_string(atlas.image.height));
    return true;
}

}

int main(int argc, char** argv) {
    const bool smokeTest = argc > 1 && std::strcmp(argv[1], "--smoke-test") == 0;

    orange::log(orange::LogLevel::Info, "Orange Engine 0.4.0 (Fase 3)");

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
            const bool assetsOk = runAssetPipeline(backend, window);
            const bool ok = assetsOk && !backend->hasError();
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
