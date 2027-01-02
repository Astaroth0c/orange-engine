#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "assets/Atlas.hpp"
#include "assets/Image.hpp"
#include "assets/Sprite.hpp"
#include "audio/Audio.hpp"
#include "core/Log.hpp"
#include "editor/Editor.hpp"
#include "physics/CharacterController.hpp"
#include "physics/Physics.hpp"
#include "render/RenderBackend.hpp"
#include "ui/UI.hpp"
#include "updater/Updater.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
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
        if (key == GLFW_KEY_J) gEditor->performPlayerAttack();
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

bool writeTestWav(const std::string& path) {
    const int sampleRate = 22050;
    const int numSamples = 2205;
    std::vector<unsigned char> pcm;
    for (int i = 0; i < numSamples; ++i) {
        const double t = (double)i / (double)sampleRate;
        const short sample = (short)(std::sin(2.0 * 3.14159265 * 440.0 * t) * 12000.0);
        pcm.push_back((unsigned char)(sample & 0xFF));
        pcm.push_back((unsigned char)((sample >> 8) & 0xFF));
    }
    std::vector<unsigned char> wav;
    auto append16 = [&wav](unsigned short value) {
        wav.push_back((unsigned char)(value & 0xFF));
        wav.push_back((unsigned char)((value >> 8) & 0xFF));
    };
    auto append32 = [&wav](unsigned int value) {
        wav.push_back((unsigned char)(value & 0xFF));
        wav.push_back((unsigned char)((value >> 8) & 0xFF));
        wav.push_back((unsigned char)((value >> 16) & 0xFF));
        wav.push_back((unsigned char)((value >> 24) & 0xFF));
    };
    auto appendText = [&wav](const char* text) {
        for (const char* p = text; *p != '\0'; ++p) wav.push_back((unsigned char)*p);
    };
    appendText("RIFF");
    append32((unsigned int)(36 + pcm.size()));
    appendText("WAVE");
    appendText("fmt ");
    append32(16);
    append16(1);
    append16(1);
    append32((unsigned int)sampleRate);
    append32((unsigned int)(sampleRate * 2));
    append16(2);
    append16(16);
    appendText("data");
    append32((unsigned int)pcm.size());
    wav.insert(wav.end(), pcm.begin(), pcm.end());
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(wav.data()), (std::streamsize)wav.size());
    return file.good();
}

bool runAudioPipeline() {
    const std::string wavPath = "smoke_tone.wav";
    if (!writeTestWav(wavPath)) return false;
    bool ok = true;

    float duration = 0.0f;
    std::string error;
    if (!orange::audio::probeAudioFile(wavPath, duration, error) || duration <= 0.0f) {
        orange::log(orange::LogLevel::Error, "Audio pipeline: falha na decodificacao: " + error);
        ok = false;
    }

    orange::audio::IAudioEngine* engine = orange::audio::createAudioEngine();
    std::string engineError;
    if (engine->initialize(engineError)) {
        const orange::audio::SoundHandle sound = engine->loadSound(wavPath);
        ok = ok && sound != 0;
        if (sound != 0) {
            engine->playSound(sound, 0.5f);
            engine->setMasterVolume(0.8f);
        }
        engine->shutdown();
        orange::log(orange::LogLevel::Info, "Audio playback testado");
    } else {
        orange::log(orange::LogLevel::Warning, "Sem device de audio; playback pulado: " + engineError);
    }
    delete engine;
    std::remove(wavPath.c_str());

    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "Audio pipeline OK" : "Audio pipeline FAILED");
    return ok;
}

bool runAIPipeline(orange::render::IRenderBackend* backend, orange::ui::UI& ui) {
    using namespace orange::assets;

    Image img;
    img.width = 32;
    img.height = 32;
    img.rgba.assign(32 * 32 * 4, 0);
    for (int i = 0; i < 32 * 32; ++i) {
        img.rgba[i * 4 + 1] = 255;
        img.rgba[i * 4 + 3] = 255;
    }
    const std::string imgPath = "smoke_ai_asset.png";
    const std::string projectPath = "smoke_ai_project.orangeproject";
    if (!savePNG(imgPath, img)) return false;

    bool ok = false;
    {
        orange::editor::Editor editor(backend, &ui);
        if (editor.importAsset(imgPath) && !editor.assets().empty()) {
            const std::string name = editor.assets().back().name;
            editor.spawnEntity(name, 600.0f, 600.0f);
            editor.spawnEntity(name, 900.0f, 600.0f);
            editor.entities()[1].aiControlled = true;
            editor.startPlaytest(1280, 720);

            const float aiXBefore = editor.entities()[1].x;
            editor.updateAI(0.5f);
            ok = editor.entities()[1].x < aiXBefore;
            ok = ok && editor.entities()[0].health == 100;

            editor.entities()[1].x = 650.0f;
            editor.updateAI(0.1f);
            editor.updateCombat(0.15f);
            ok = ok && editor.entities()[0].health == 90;

            if (ok && editor.saveProject(projectPath)) {
                orange::editor::Editor loaded(backend, &ui);
                if (loaded.loadProject(projectPath)) {
                    ok = loaded.entities().size() == 2 && loaded.entities()[1].aiControlled;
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
    std::remove((projectPath + ".bak").c_str());
    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "AI pipeline OK" : "AI pipeline FAILED");
    return ok;
}

bool runCombatPipeline(orange::render::IRenderBackend* backend, orange::ui::UI& ui) {
    using namespace orange::assets;

    Image img;
    img.width = 32;
    img.height = 32;
    img.rgba.assign(32 * 32 * 4, 0);
    for (int i = 0; i < 32 * 32; ++i) {
        img.rgba[i * 4 + 2] = 255;
        img.rgba[i * 4 + 3] = 255;
    }
    const std::string imgPath = "smoke_combat_asset.png";
    const std::string projectPath = "smoke_combat_project.orangeproject";
    if (!savePNG(imgPath, img)) return false;

    bool ok = false;
    {
        orange::editor::Editor editor(backend, &ui);
        if (editor.importAsset(imgPath) && !editor.assets().empty()) {
            const std::string name = editor.assets().back().name;
            editor.spawnEntity(name, 600.0f, 600.0f);
            editor.spawnEntity(name, 660.0f, 600.0f);
            editor.spawnEntity(name, 1000.0f, 600.0f);
            editor.entities()[0].facing = 1.0f;
            editor.startPlaytest(1280, 720);

            editor.performAttack(0);
            editor.updateCombat(0.15f);
            ok = editor.entities()[1].health == 90 && editor.entities()[1].hitstunTime > 0.0f;
            ok = ok && editor.entities()[2].health == 100;

            editor.updateCombat(0.2f);
            editor.entities()[1].x = 660.0f;
            editor.performAttack(0);
            editor.updateCombat(0.15f);
            ok = ok && editor.entities()[1].health == 80;
            ok = ok && editor.entities()[2].health == 100;

            if (ok && editor.saveProject(projectPath)) {
                orange::editor::Editor loaded(backend, &ui);
                if (loaded.loadProject(projectPath)) {
                    ok = loaded.entities().size() == 3 && loaded.entities()[1].health == 80;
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
    std::remove((projectPath + ".bak").c_str());
    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "Combat pipeline OK" : "Combat pipeline FAILED");
    return ok;
}

bool runSpecialPipeline(orange::render::IRenderBackend* backend, orange::ui::UI& ui,
                        GLFWwindow* window) {
    using namespace orange::assets;

    Image img;
    img.width = 64;
    img.height = 32;
    img.rgba.assign(64 * 32 * 4, 0);
    for (int i = 0; i < 64 * 32; ++i) {
        img.rgba[i * 4 + 1] = 200;
        img.rgba[i * 4 + 3] = 255;
    }
    const std::string imgPath = "smoke_special_asset.png";
    const std::string projectPath = "smoke_special_project.orangeproject";
    if (!savePNG(imgPath, img)) return false;

    bool ok = false;
    {
        orange::editor::Editor editor(backend, &ui);
        if (editor.importAsset(imgPath) && !editor.assets().empty()) {
            const std::string assetName = editor.assets().back().name;
            orange::animation::AnimationClip specialClip;
            specialClip.name = "special_anim";
            specialClip.loop = true;
            specialClip.frames.push_back(orange::animation::AnimFrame{assetName, 0, 0, 32, 32, 0.1f});
            specialClip.frames.push_back(orange::animation::AnimFrame{assetName, 32, 0, 32, 32, 0.1f});
            editor.addAnimation(specialClip);
            orange::animation::AnimationClip bgClip;
            bgClip.name = "bg";
            bgClip.loop = true;
            bgClip.frames.push_back(orange::animation::AnimFrame{assetName, 0, 0, 32, 32, 0.1f});
            bgClip.frames.push_back(orange::animation::AnimFrame{assetName, 32, 0, 32, 32, 0.1f});
            editor.addAnimation(bgClip);

            editor.spawnEntity(assetName, 640.0f, 100.0f);
            orange::editor::Entity& e = editor.entities()[0];
            e.animation = "special_anim";
            e.special.animation = "special_anim";
            e.special.triggerTime = 0.15f;
            e.special.backgroundClip = "bg";
            e.special.freezeDuration = 0.2f;

            editor.spawnEntity(assetName, 900.0f, 100.0f);
            orange::editor::Entity& e2 = editor.entities()[1];
            e2.animation = "";
            e2.special.animation = "special_anim";
            e2.special.triggerTime = 0.05f;
            e2.special.backgroundClip = "bg";
            e2.special.freezeDuration = 1.0f;

            editor.startPlaytest(1280, 720);
            backend->beginFrame({});
            backend->beginOverlay(1280, 720);
            editor.renderScene(1280, 720, 0.1f);
            ok = !editor.fx().backgroundActive();
            editor.renderScene(1280, 720, 0.1f);
            ok = ok && editor.fx().backgroundActive() && editor.fx().freezeActive();
            ok = ok && editor.fx().clipName() == "bg" && editor.fx().freezeDuration() == 0.2f;

            const float yBefore = editor.entities()[0].y;
            editor.updatePlaytest(0.1f, 0.0f, false);
            ok = ok && editor.entities()[0].y == yBefore;
            editor.updatePlaytest(0.15f, 0.0f, false);
            ok = ok && !editor.fx().freezeActive();
            backend->endFrame(window);

            if (ok && editor.saveProject(projectPath)) {
                orange::editor::Editor loaded(backend, &ui);
                if (loaded.loadProject(projectPath)) {
                    ok = loaded.entities().size() == 2 &&
                         loaded.entities()[0].special.animation == "special_anim" &&
                         loaded.entities()[0].special.triggerTime == 0.15f &&
                         loaded.entities()[0].special.backgroundClip == "bg" &&
                         loaded.entities()[0].special.freezeDuration == 0.2f &&
                         loaded.entities()[1].special.freezeDuration == 1.0f;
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
    std::remove((projectPath + ".bak").c_str());
    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "Special pipeline OK" : "Special pipeline FAILED");
    return ok;
}

bool runFxPipeline(orange::render::IRenderBackend* backend, orange::ui::UI& ui,
                   GLFWwindow* window) {
    using namespace orange::assets;

    Image img;
    img.width = 32;
    img.height = 32;
    img.rgba.assign(32 * 32 * 4, 0);
    for (int i = 0; i < 32 * 32; ++i) {
        img.rgba[i * 4 + 0] = 200;
        img.rgba[i * 4 + 3] = 255;
    }
    const std::string imgPath = "smoke_fx_asset.png";
    const std::string projectPath = "smoke_fx_project.orangeproject";
    if (!savePNG(imgPath, img)) return false;

    bool ok = false;
    {
        orange::editor::Editor editor(backend, &ui);
        if (editor.importAsset(imgPath) && !editor.assets().empty()) {
            const std::string assetName = editor.assets().back().name;
            orange::animation::AnimationClip bgClip;
            bgClip.name = "bg";
            bgClip.loop = true;
            bgClip.frames.push_back(orange::animation::AnimFrame{assetName, 0, 0, 32, 32, 0.1f});
            bgClip.frames.push_back(orange::animation::AnimFrame{assetName, 32, 0, 32, 32, 0.1f});
            editor.addAnimation(bgClip);
            editor.fx().setClip("bg");
            editor.fx().setFreezeDuration(0.2f);
            editor.fx().setEnabled(true);
            editor.spawnEntity(assetName, 640.0f, 100.0f);
            editor.startPlaytest(1280, 720);
            editor.triggerSuperBackground();
            ok = editor.fx().backgroundActive() && editor.fx().freezeActive();

            const float yBefore = editor.entities()[0].y;
            const float bgTimeBefore = editor.fx().backgroundTime();
            editor.updatePlaytest(0.1f, 0.0f, false);
            ok = ok && editor.entities()[0].y == yBefore;
            ok = ok && editor.fx().backgroundTime() > bgTimeBefore;

            editor.updatePlaytest(0.15f, 0.0f, false);
            ok = ok && !editor.fx().freezeActive() && !editor.fx().backgroundActive();
            const float yAfterFreeze = editor.entities()[0].y;
            for (int i = 0; i < 30; ++i) editor.updatePlaytest(1.0f / 60.0f, 0.0f, false);
            ok = ok && editor.entities()[0].y > yAfterFreeze;

            if (ok && editor.saveProject(projectPath)) {
                orange::editor::Editor loaded(backend, &ui);
                if (loaded.loadProject(projectPath)) {
                    ok = loaded.fx().clipName() == "bg" &&
                         loaded.fx().freezeDuration() == 0.2f &&
                         loaded.fx().enabled();
                } else {
                    ok = false;
                }
            } else {
                ok = false;
            }

            backend->beginFrame({});
            backend->beginOverlay(1280, 720);
            editor.renderScene(1280, 720, 0.016f);
            backend->endFrame(window);
        }
    }

    std::remove(imgPath.c_str());
    std::remove(projectPath.c_str());
    std::remove((projectPath + ".bak").c_str());
    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "FX pipeline OK" : "FX pipeline FAILED");
    return ok;
}

bool runUpdaterPipeline() {
    using namespace orange::updater;
    bool ok = true;
    ok = ok && compareVersion("0.8.0", "0.9.0") < 0;
    ok = ok && compareVersion("0.9.0", "0.9.0") == 0;
    ok = ok && compareVersion("0.10.0", "0.9.0") > 0;
    ok = ok && compareVersion("1.0.0", "0.9.9") > 0;

    const std::string manifest =
        "{\"version\":\"0.9.0\",\"url\":\"https://example.com/orange-engine.zip\",\"sha256\":\"abc123\"}";
    std::string error;
    const UpdatePlan plan = planUpdate("0.8.0", manifest, error);
    ok = ok && plan.available && plan.release.version == "0.9.0";
    const UpdatePlan noPlan = planUpdate("0.9.0", manifest, error);
    ok = ok && !noPlan.available;

    const std::string abcPath = "smoke_sha_abc.txt";
    {
        std::ofstream file(abcPath, std::ios::binary);
        file << "abc";
    }
    const std::string hash = sha256File(abcPath, error);
    ok = ok && hash == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    ok = ok && validateSha256File(abcPath, hash, error);
    ok = ok && !validateSha256File(abcPath,
        "0000000000000000000000000000000000000000000000000000000000000000", error);

    const std::string targetPath = "smoke_target.bin";
    const std::string stagedPath = "smoke_staged.bin";
    {
        std::ofstream file(targetPath, std::ios::binary);
        file << "old";
    }
    {
        std::ofstream file(stagedPath, std::ios::binary);
        file << "new";
    }
    const std::string stagedHash = sha256File(stagedPath, error);
    ok = ok && applyUpdate(stagedPath, targetPath, stagedHash, error);
    std::ifstream check(targetPath, std::ios::binary);
    const std::string content((std::istreambuf_iterator<char>(check)),
                              std::istreambuf_iterator<char>());
    ok = ok && content == "new";

    std::remove(abcPath.c_str());
    std::remove(targetPath.c_str());
    std::remove((targetPath + ".bak").c_str());

    orange::log(ok ? orange::LogLevel::Info : orange::LogLevel::Error,
                ok ? "Updater pipeline OK" : "Updater pipeline FAILED");
    return ok;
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

    orange::log(orange::LogLevel::Info, "Orange Engine 0.13.2 (AI)");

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

    orange::audio::IAudioEngine* audio = orange::audio::createAudioEngine();
    std::string audioError;
    const bool audioReady = audio->initialize(audioError);
    if (audioReady) {
        orange::log(orange::LogLevel::Info, "Audio inicializado");
    } else {
        orange::log(orange::LogLevel::Warning, "Audio indisponivel: " + audioError);
    }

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
        editor.setAudioEngine(audioReady ? audio : nullptr);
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
            const bool audioOk = runAudioPipeline();
            const bool updaterOk = runUpdaterPipeline();
            const bool fxOk = runFxPipeline(backend, ui, window);
            const bool specialOk = runSpecialPipeline(backend, ui, window);
            const bool combatOk = runCombatPipeline(backend, ui);
            const bool aiOk = runAIPipeline(backend, ui);
            const bool ok = assetsOk && editorOk && animationOk && physicsOk && audioOk && updaterOk && fxOk && specialOk && combatOk && aiOk && !backend->hasError();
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
                    editor.updateCombat(dt);
                    editor.updateAI(dt);
                } else if (!gDroppedFiles.empty()) {
                    editor.handleFilesDropped(gDroppedFiles, mouse.x, mouse.y);
                    gDroppedFiles.clear();
                }
                renderFrame(mouse, dt);
            }
        }
        gEditor = nullptr;
    }

    audio->shutdown();
    delete audio;
    delete backend;
    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
