#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "assets/Atlas.hpp"
#include "assets/Image.hpp"
#include "assets/Sprite.hpp"
#include "core/Log.hpp"
#include "editor/Editor.hpp"
#include "physics/CharacterController.hpp"
#include "physics/Physics.hpp"
#include "render/RenderBackend.hpp"
#include "ui/UI.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

std::vector<std::string> gDroppedFiles;
orange::editor::Editor* gEditor = nullptr;
bool gJumpQueued = false;

void dropCallback(GLFWwindow*, int count, const char** paths) {
    gDroppedFiles.assign(paths, paths + count);
}

void keyCallback(GLFWwindow*, int key, int, int action, int) {
    if (action != GLFW_PRESS || gEditor == nullptr) return;
    if (gEditor->playMode()) {
        if (key == GLFW_KEY_SPACE) gJumpQueued = true;
        return;
    }
    using orange::editor::EditorAction;
    switch (key) {
        case GLFW_KEY_DELETE:
            gEditor->onAction(EditorAction::DeleteSelected);
            break;
        case GLFW_KEY_R:
            gEditor->onAction(EditorAction::RotateCW);
            break;
        case GLFW_KEY_F:
            gEditor->onAction(EditorAction::RotateCCW);
            break;
        case GLFW_KEY_E:
            gEditor->onAction(EditorAction::ScaleUp);
            break;
        case GLFW_KEY_Q:
            gEditor->onAction(EditorAction::ScaleDown);
            break;
        default:
            break;
    }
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

    const std::vector<orange::assets::SpriteFrame> grid = orange::assets::sliceGrid(loaded, 2, 2);
    std::vector<orange::assets::SpriteFrame> trimmed;
    for (const orange::assets::SpriteFrame& f : grid) {
        trimmed.push_back(orange::assets::trimFrame(loaded, f));
    }
    const orange::assets::AtlasResult atlas = orange::assets::packAtlas(loaded, trimmed);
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

bool runEditorPipeline(orange::render::IRenderBackend* backend, orange::ui::UI& ui,
                       GLFWwindow* window) {
    using namespace orange::assets;

    Image img;
    img.width = 32;
    img.height = 32;
    img.rgba.assign(32 * 32 * 4, 0);
    for (int i = 0; i < 32 * 32; ++i) {
        img.rgba[i * 4 + 0] = 255;
        img.rgba[i * 4 + 3] = 255;
    }
    const std::string imgPath = "smoke_editor_asset.png";
    const std::string projectPath = "smoke_project.orangeproject";
    if (!savePNG(imgPath, img)) return false;

    bool ok = false;
    {
        orange::editor::Editor editor(backend, &ui);
        if (editor.importAsset(imgPath) && !editor.assets().empty()) {
            editor.spawnEntity(editor.assets().back().name, 120.0f, 140.0f);
            editor.entities()[0].rotation = 45.0f;
            editor.entities()[0].scale = 1.5f;
            if (editor.saveProject(projectPath)) {
                orange::editor::Editor loaded(backend, &ui);
                if (loaded.loadProject(projectPath)) {
                    ok = loaded.entities().size() == 1 && loaded.assets().size() == 1 &&
                         loaded.entities()[0].rotation == 45.0f &&
                         loaded.entities()[0].scale == 1.5f;
                    if (ok) {
                        backend->beginFrame({});
                        backend->beginOverlay(1280, 720);
                        loaded.renderScene(1280, 720, 0.016f);
                        backend->endFrame(window);
                    }
                }
            }
        }
    }

    std::remove(imgPath.c_str());
    std::remove(projectPath.c_str());
    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "Editor pipeline OK" : "Editor pipeline FAILED");
    return ok;
}

bool runAnimationPipeline(orange::render::IRenderBackend* backend, orange::ui::UI& ui,
                          GLFWwindow* window) {
    using namespace orange::assets;

    Image sheet;
    sheet.width = 64;
    sheet.height = 32;
    sheet.rgba.assign(64 * 32 * 4, 0);
    for (int i = 0; i < 64 * 32; ++i) {
        sheet.rgba[i * 4 + 0] = 255;
        sheet.rgba[i * 4 + 1] = 128;
        sheet.rgba[i * 4 + 3] = 255;
    }
    const std::string imgPath = "smoke_anim_asset.png";
    const std::string projectPath = "smoke_anim_project.orangeproject";
    if (!savePNG(imgPath, sheet)) return false;

    bool ok = false;
    {
        orange::editor::Editor editor(backend, &ui);
        if (editor.importAsset(imgPath) && !editor.assets().empty()) {
            const std::string assetName = editor.assets().back().name;
            orange::animation::AnimationClip clip;
            clip.name = "walk";
            clip.loop = true;
            clip.frames.push_back(orange::animation::AnimFrame{assetName, 0, 0, 32, 32, 0.1f});
            clip.frames.push_back(orange::animation::AnimFrame{assetName, 32, 0, 32, 32, 0.1f});
            editor.addAnimation(clip);
            editor.spawnEntity(assetName, 200.0f, 200.0f);
            editor.entities()[0].animation = "walk";

            ok = orange::animation::sampleClip(clip, 0.0f) == 0 &&
                 orange::animation::sampleClip(clip, 0.15f) == 1 &&
                 orange::animation::sampleClip(clip, 0.25f) == 0;
            if (ok && editor.saveProject(projectPath)) {
                orange::editor::Editor loaded(backend, &ui);
                if (loaded.loadProject(projectPath)) {
                    ok = loaded.entities().size() == 1 &&
                         loaded.entities()[0].animation == "walk" &&
                         loaded.animations().size() == 1 &&
                         loaded.animations()[0].frames.size() == 2;
                    if (ok) {
                        backend->beginFrame({});
                        backend->beginOverlay(1280, 720);
                        loaded.renderScene(1280, 720, 0.15f);
                        backend->endFrame(window);
                    }
                } else {
                    ok = false;
                }
            } else {
                ok = false;
            }
        }
    }

    std::remove(imgPath.c_str());
    std::remove(projectPath.c_str());
    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "Animation pipeline OK" : "Animation pipeline FAILED");
    return ok;
}

}

bool runPhysicsPipeline(orange::render::IRenderBackend* backend, orange::ui::UI& ui,
                        GLFWwindow* window) {
    using namespace orange::physics;

    IPhysicsWorld* world = createPhysicsWorld();
    world->setGravity(orange::Vec2{0.0f, 980.0f});

    Body ground;
    ground.type = BodyType::Static;
    ground.position = orange::Vec2{640.0f, 700.0f};
    ground.collider.shape = ShapeType::AABB;
    ground.collider.halfW = 640.0f;
    ground.collider.halfH = 20.0f;
    world->addBody(ground);

    Body falling;
    falling.type = BodyType::Dynamic;
    falling.position = orange::Vec2{640.0f, 100.0f};
    falling.collider.shape = ShapeType::AABB;
    falling.collider.halfW = 16.0f;
    falling.collider.halfH = 16.0f;
    falling.friction = 0.4f;
    const int bodyId = world->addBody(falling);

    for (int i = 0; i < 240; ++i) world->step(1.0f / 60.0f);
    Body& body = world->getBody(bodyId);
    bool ok = body.grounded && body.position.y > 630.0f && body.position.y < 685.0f;

    CharacterController controller(world, bodyId);
    const float xBefore = body.position.x;
    controller.move(1.0f);
    controller.jump();
    world->step(1.0f / 60.0f);
    ok = ok && body.velocity.y < 0.0f && body.position.x > xBefore;
    delete world;

    orange::assets::Image img;
    img.width = 32;
    img.height = 32;
    img.rgba.assign(32 * 32 * 4, 0);
    for (int i = 0; i < 32 * 32; ++i) {
        img.rgba[i * 4 + 0] = 255;
        img.rgba[i * 4 + 3] = 255;
    }
    const std::string imgPath = "smoke_physics_asset.png";
    if (!orange::assets::savePNG(imgPath, img)) return false;
    {
        orange::editor::Editor editor(backend, &ui);
        if (editor.importAsset(imgPath) && !editor.assets().empty()) {
            editor.spawnEntity(editor.assets().back().name, 640.0f, 100.0f);
            editor.startPlaytest(1280, 720);
            for (int i = 0; i < 240; ++i) editor.updatePlaytest(1.0f / 60.0f, 0.0f, false);
            const float landedY = editor.entities()[0].y;
            ok = ok && landedY > 630.0f && landedY < 685.0f;
            editor.updatePlaytest(1.0f / 60.0f, 0.0f, true);
            ok = ok && editor.entities()[0].y < landedY;
            backend->beginFrame({});
            backend->beginOverlay(1280, 720);
            editor.renderScene(1280, 720, 0.016f);
            backend->endFrame(window);
        }
    }
    std::remove(imgPath.c_str());
    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "Physics pipeline OK" : "Physics pipeline FAILED");
    return ok;
}

int main(int argc, char** argv) {
    const bool smokeTest = argc > 1 && std::strcmp(argv[1], "--smoke-test") == 0;

    orange::log(orange::LogLevel::Info, "Orange Engine 0.7.0 (Fase 6)");

    if (glfwInit() != GLFW_TRUE) {
        orange::log(orange::LogLevel::Error, "Failed to initialize glfw");
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    if (smokeTest) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Orange Engine Editor", nullptr, nullptr);
    if (window == nullptr) {
        orange::log(orange::LogLevel::Error, "Failed to create window");
        glfwTerminate();
        return 1;
    }
    glfwSetDropCallback(window, dropCallback);
    glfwSetKeyCallback(window, keyCallback);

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

        orange::editor::Editor editor(backend, &ui);
        gEditor = &editor;
        if (fileExists("meu_projeto.orangeproject")) {
            editor.loadProject("meu_projeto.orangeproject");
        }

        auto renderFrame = [&](const orange::ui::MouseState& mouse, float dt) {
            backend->beginFrame({});
            int width = 0;
            int height = 0;
            glfwGetFramebufferSize(window, &width, &height);
            ui.beginFrame(width, height, mouse);
            editor.renderScene(width, height, dt);
            editor.buildUI(mouse, width, height);
            backend->endFrame(window);
        };

        if (smokeTest) {
            renderFrame({}, 0.016f);
            const bool assetsOk = runAssetPipeline(backend, window);
            const bool editorOk = runEditorPipeline(backend, ui, window);
            const bool animationOk = runAnimationPipeline(backend, ui, window);
            const bool physicsOk = runPhysicsPipeline(backend, ui, window);
            const bool ok = assetsOk && editorOk && animationOk && physicsOk && !backend->hasError();
            orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                        ok ? "SMOKE TEST OK" : "SMOKE TEST FAILED");
            exitCode = ok ? 0 : 1;
        } else {
            orange::ui::MouseState mouse;
            bool prevLeft = false;
            double lastTime = glfwGetTime();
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
                const double now = glfwGetTime();
                const float dt = (float)(now - lastTime);
                lastTime = now;
                if (editor.playMode()) {
                    float moveDir = 0.0f;
                    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS ||
                        glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) moveDir -= 1.0f;
                    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS ||
                        glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) moveDir += 1.0f;
                    editor.updatePlaytest(dt, moveDir, gJumpQueued);
                    gJumpQueued = false;
                } else if (!gDroppedFiles.empty()) {
                    editor.handleFilesDropped(gDroppedFiles, mouse.x, mouse.y);
                    gDroppedFiles.clear();
                }
                renderFrame(mouse, dt);
            }
        }
        gEditor = nullptr;
    }

    delete backend;
    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
