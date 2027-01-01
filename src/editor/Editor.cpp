#include "editor/Editor.hpp"

#include "assets/Image.hpp"
#include "editor/Project.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

namespace orange::editor {

namespace {
const orange::render::Color panelBg{0.13f, 0.14f, 0.17f, 1.0f};
const orange::render::Color titleBg{0.20f, 0.22f, 0.28f, 1.0f};
const orange::render::Color rowHover{0.25f, 0.27f, 0.33f, 1.0f};
const orange::render::Color rowSelected{0.35f, 0.25f, 0.10f, 1.0f};
const orange::render::Color gridColor{0.18f, 0.19f, 0.23f, 1.0f};
const orange::render::Color selectionColor{1.0f, 0.8f, 0.2f, 1.0f};
const orange::render::Color groundColor{0.30f, 0.32f, 0.36f, 1.0f};
}

Editor::Editor(orange::render::IRenderBackend* backend, orange::ui::UI* ui)
    : backend_(backend), ui_(ui) {
}

Editor::~Editor() {
    stopPlaytest();
    clearAll();
}

AssetEntry* Editor::findAsset(const std::string& name) {
    for (AssetEntry& asset : assets_) {
        if (asset.name == name) return &asset;
    }
    return nullptr;
}

orange::animation::AnimationClip* Editor::findClip(const std::string& name) {
    for (orange::animation::AnimationClip& clip : animations_) {
        if (clip.name == name) return &clip;
    }
    return nullptr;
}

void Editor::clearAll() {
    for (AssetEntry& asset : assets_) {
        if (asset.texture != 0) backend_->destroyTexture(asset.texture);
    }
    assets_.clear();
    entities_.clear();
    animations_.clear();
    selected_ = -1;
    selectedClip_ = -1;
    fx_.triggerEnd();
}

void Editor::playSound(const std::string& name) {
    if (audio_ == nullptr) return;
    orange::audio::SoundHandle handle = 0;
    const auto it = sounds_.find(name);
    if (it != sounds_.end()) {
        handle = it->second;
    } else {
        const std::string path = "sounds/" + name + ".wav";
        std::ifstream file(path, std::ios::binary);
        if (!file.good()) return;
        handle = audio_->loadSound(path);
        if (handle == 0) return;
        sounds_[name] = handle;
    }
    audio_->playSound(handle, 0.6f);
}

bool Editor::importAsset(const std::string& filePath) {
    orange::assets::Image image;
    std::string error;
    if (!orange::assets::loadImage(filePath, image, error)) {
        statusMessage_ = "Falha ao importar: " + error;
        return false;
    }

    std::string name = filePath;
    const size_t slash = name.find_last_of("/\\");
    if (slash != std::string::npos) name = name.substr(slash + 1);
    const size_t dot = name.find_last_of('.');
    if (dot != std::string::npos) name = name.substr(0, dot);
    std::string unique = name;
    int counter = 1;
    while (findAsset(unique) != nullptr) {
        unique = name + "_" + std::to_string(counter++);
    }

    const orange::render::TextureHandle texture =
        backend_->createTexture(image.width, image.height, image.rgba.data());
    if (texture == 0) {
        statusMessage_ = "Falha ao criar textura do asset";
        return false;
    }
    assets_.push_back(AssetEntry{unique, filePath, image.width, image.height, texture});
    statusMessage_ = "Asset importado: " + unique;
    playSound("import");
    return true;
}

void Editor::spawnEntity(const std::string& asset, float x, float y) {
    entities_.push_back(Entity{asset, x, y, 0.0f, 1.0f, "", 0.0f});
}

void Editor::addAnimation(const orange::animation::AnimationClip& clip) {
    animations_.push_back(clip);
    selectedClip_ = (int)animations_.size() - 1;
}

void Editor::createClipFromAsset() {
    AssetEntry* asset = findAsset(selectedAsset_);
    if (asset == nullptr) {
        statusMessage_ = "Selecione um asset no browser";
        return;
    }
    const int cols = asset->width / 32;
    const int rows = asset->height / 32;
    if (cols < 1 || rows < 1) {
        statusMessage_ = "Asset menor que 32x32";
        return;
    }
    orange::animation::AnimationClip clip;
    clip.name = asset->name + "_anim";
    clip.loop = true;
    for (int row = 0; row < rows; ++row) {
        for (int col = 0; col < cols; ++col) {
            clip.frames.push_back(orange::animation::AnimFrame{
                asset->name, col * 32, row * 32, 32, 32, 0.1f});
        }
    }
    addAnimation(clip);
    statusMessage_ = "Clip criado: " + clip.name;
}

bool Editor::saveProject(const std::string& path) {
    ProjectData data;
    for (const AssetEntry& a : assets_) data.assets.push_back(ProjectData::AssetRecord{a.name, a.path});
    for (const Entity& e : entities_) {
        data.entities.push_back(ProjectData::EntityRecord{e.asset, e.x, e.y, e.rotation, e.scale, e.animation, e.special, e.health, e.aiControlled});
    }
    data.animations = animations_;
    data.superBackground.clip = fx_.clipName();
    data.superBackground.freezeDuration = fx_.freezeDuration();
    data.superBackground.enabled = fx_.enabled();
    std::string error;
    if (!saveProjectFile(path, data, error)) {
        statusMessage_ = error;
        return false;
    }
    projectPath_ = path;
    statusMessage_ = "Projeto salvo: " + path;
    return true;
}

bool Editor::loadProject(const std::string& path) {
    ProjectData data;
    std::string error;
    if (!loadProjectFile(path, data, error)) {
        statusMessage_ = error;
        return false;
    }
    clearAll();
    for (const ProjectData::AssetRecord& a : data.assets) {
        if (importAsset(a.path)) assets_.back().name = a.name;
    }
    for (const orange::animation::AnimationClip& clip : data.animations) {
        animations_.push_back(clip);
    }
    fx_.setClip(data.superBackground.clip);
    fx_.setFreezeDuration(data.superBackground.freezeDuration);
    fx_.setEnabled(data.superBackground.enabled);
    for (const ProjectData::EntityRecord& e : data.entities) {
        if (findAsset(e.asset) == nullptr) continue;
        spawnEntity(e.asset, e.x, e.y);
        Entity& entity = entities_.back();
        entity.rotation = e.rotation;
        entity.scale = e.scale;
        entity.animation = e.animation;
        entity.special = e.special;
        entity.specialTriggered = false;
        entity.health = e.health;
        entity.aiControlled = e.aiControlled;
    }
    projectPath_ = path;
    statusMessage_ = "Projeto carregado: " + path;
    return true;
}

void Editor::handleFilesDropped(const std::vector<std::string>& files, float x, float y) {
    for (const std::string& file : files) {
        const bool overBrowser = orange::ui::contains(browserRect_, x, y);
        if (!importAsset(file)) continue;
        if (!overBrowser) spawnEntity(assets_.back().name, x, y);
    }
}

void Editor::checkSpecialTrigger(Entity& e) {
    if (e.special.animation.empty()) return;
    if (e.animation != e.special.animation) {
        e.specialTriggered = false;
        return;
    }
    if (!e.specialTriggered && e.animTime >= e.special.triggerTime) {
        e.specialTriggered = true;
        fx_.setClip(e.special.backgroundClip);
        fx_.setFreezeDuration(e.special.freezeDuration);
        fx_.trigger();
    }
}

void Editor::performAttack(int entityIndex) {
    if (entityIndex < 0 || entityIndex >= (int)entities_.size()) return;
    Entity& e = entities_[entityIndex];
    if (e.hitstunTime > 0.0f || e.attackTime >= 0.0f || e.health <= 0) return;
    e.attackTime = 0.0f;
    e.attackHitDone = false;
}

void Editor::performPlayerAttack() {
    if (playerEntity_ >= 0) performAttack(playerEntity_);
}

void Editor::updateCombat(float dt) {
    for (size_t i = 0; i < entities_.size(); ++i) {
        Entity& e = entities_[i];
        if (e.hitstunTime > 0.0f) e.hitstunTime -= dt;
        if (e.attackTime < 0.0f) continue;
        e.attackTime += dt;
        const float activeStart = 0.1f;
        const float activeEnd = 0.2f;
        if (!e.attackHitDone && e.attackTime >= activeStart && e.attackTime <= activeEnd) {
            AssetEntry* attackerAsset = findAsset(e.asset);
            const float hw = attackerAsset != nullptr ? attackerAsset->width * e.scale / 2.0f : 16.0f;
            const float hitboxCx = e.x + e.facing * (hw + 20.0f);
            const float hitboxCy = e.y;
            const float hitboxHw = 20.0f;
            const float hitboxHh = 20.0f;
            for (size_t j = 0; j < entities_.size(); ++j) {
                if (j == i) continue;
                Entity& target = entities_[j];
                if (target.health <= 0) continue;
                AssetEntry* targetAsset = findAsset(target.asset);
                const float thw = targetAsset != nullptr ? targetAsset->width * target.scale / 2.0f : 16.0f;
                const float thh = targetAsset != nullptr ? targetAsset->height * target.scale / 2.0f : 16.0f;
                const bool overlapX = std::abs(hitboxCx - target.x) <= hitboxHw + thw;
                const bool overlapY = std::abs(hitboxCy - target.y) <= hitboxHh + thh;
                if (overlapX && overlapY) {
                    target.health -= 10;
                    if (target.health < 0) target.health = 0;
                    target.hitstunTime = 0.3f;
                    target.x += e.facing * 20.0f;
                    e.attackHitDone = true;
                    playSound("hit");
                    break;
                }
            }
        }
        if (e.attackTime > 0.3f) e.attackTime = -1.0f;
    }
}

void Editor::updateAI(float dt) {
    if (!playMode_ || playerEntity_ < 0 || playerEntity_ >= (int)entities_.size()) return;
    Entity& player = entities_[playerEntity_];
    for (size_t i = 0; i < entities_.size(); ++i) {
        Entity& e = entities_[i];
        if ((int)i == playerEntity_ || !e.aiControlled) continue;
        if (e.aiCooldown > 0.0f) e.aiCooldown -= dt;
        if (e.health <= 0 || e.hitstunTime > 0.0f || e.attackTime >= 0.0f) continue;
        const float dx = player.x - e.x;
        const float distance = std::abs(dx);
        if (distance > 1.0f) e.facing = dx > 0.0f ? 1.0f : -1.0f;
        if (distance > 70.0f) {
            e.x += e.facing * 120.0f * dt;
        } else if (e.aiCooldown <= 0.0f) {
            performAttack((int)i);
            e.aiCooldown = 0.6f;
        }
    }
}

void Editor::onAction(EditorAction action) {
    if (selected_ < 0 || selected_ >= (int)entities_.size()) return;
    Entity& e = entities_[selected_];
    switch (action) {
        case EditorAction::DeleteSelected:
            entities_.erase(entities_.begin() + selected_);
            selected_ = -1;
            break;
        case EditorAction::RotateCW:
            e.rotation += 15.0f;
            break;
        case EditorAction::RotateCCW:
            e.rotation -= 15.0f;
            break;
        case EditorAction::ScaleUp:
            e.scale += 0.1f;
            break;
        case EditorAction::ScaleDown:
            if (e.scale > 0.1f) e.scale -= 0.1f;
            break;
    }
}

void Editor::drawEntityFrame(AssetEntry* asset, const orange::animation::AnimFrame& frame,
                             const Entity& entity) {
    const float u0 = (float)frame.srcX / (float)asset->width;
    const float v0 = (float)frame.srcY / (float)asset->height;
    const float u1 = (float)(frame.srcX + frame.srcW) / (float)asset->width;
    const float v1 = (float)(frame.srcY + frame.srcH) / (float)asset->height;
    backend_->drawTexturedRectRotated(asset->texture, entity.x, entity.y,
                                      frame.srcW * entity.scale, frame.srcH * entity.scale,
                                      entity.rotation, u0, v0, u1, v1);
}

void Editor::renderScene(int width, int height, float dt) {
    for (int x = 0; x < width; x += 32) {
        backend_->drawRect((float)x, 0.0f, 1.0f, (float)height, gridColor);
    }
    for (int y = 0; y < height; y += 32) {
        backend_->drawRect(0.0f, (float)y, (float)width, 1.0f, gridColor);
    }
    if (playMode_) {
        backend_->drawRect(groundRect_.x, groundRect_.y, groundRect_.w, groundRect_.h, groundColor);
    }
    if (fx_.backgroundActive()) {
        orange::animation::AnimationClip* clip = findClip(fx_.clipName());
        if (clip != nullptr && !clip->frames.empty()) {
            const int index = orange::animation::sampleClip(*clip, fx_.backgroundTime());
            if (index >= 0) {
                const orange::animation::AnimFrame& f = clip->frames[index];
                AssetEntry* asset = findAsset(f.asset);
                if (asset != nullptr) {
                    const float u0 = (float)f.srcX / (float)asset->width;
                    const float v0 = (float)f.srcY / (float)asset->height;
                    const float u1 = (float)(f.srcX + f.srcW) / (float)asset->width;
                    const float v1 = (float)(f.srcY + f.srcH) / (float)asset->height;
                    backend_->drawTexturedRect(asset->texture, 0.0f, 0.0f, (float)width, (float)height,
                                               u0, v0, u1, v1);
                }
            }
        }
    }
    const float entityDt = (playMode_ && fx_.freezeActive()) ? 0.0f : dt;
    for (Entity& e : entities_) {
        AssetEntry* asset = findAsset(e.asset);
        if (asset == nullptr) continue;
        if (!e.animation.empty()) {
            orange::animation::AnimationClip* clip = findClip(e.animation);
            if (clip != nullptr && !clip->frames.empty()) {
                e.animTime += entityDt;
                const int index = orange::animation::sampleClip(*clip, e.animTime);
                if (index >= 0) drawEntityFrame(asset, clip->frames[index], e);
                if (playMode_ && !fx_.freezeActive()) checkSpecialTrigger(e);
                continue;
            }
        }
        backend_->drawTexturedRectRotated(asset->texture, e.x, e.y,
                                          asset->width * e.scale, asset->height * e.scale,
                                          e.rotation, 0.0f, 0.0f, 1.0f, 1.0f);
    }
    if (selected_ >= 0 && selected_ < (int)entities_.size()) {
        const Entity& e = entities_[selected_];
        AssetEntry* asset = findAsset(e.asset);
        if (asset != nullptr) {
            const float w = asset->width * e.scale;
            const float h = asset->height * e.scale;
            const float x0 = e.x - w / 2.0f;
            const float y0 = e.y - h / 2.0f;
            backend_->drawRect(x0 - 2.0f, y0 - 2.0f, w + 4.0f, 2.0f, selectionColor);
            backend_->drawRect(x0 - 2.0f, y0 + h, w + 4.0f, 2.0f, selectionColor);
            backend_->drawRect(x0 - 2.0f, y0 - 2.0f, 2.0f, h + 4.0f, selectionColor);
            backend_->drawRect(x0 + w, y0 - 2.0f, 2.0f, h + 4.0f, selectionColor);
        }
    }
    if (previewPlaying_ && selectedClip_ >= 0 && selectedClip_ < (int)animations_.size()) {
        previewTime_ += dt;
    }
}

void Editor::buildUI(const orange::ui::MouseState& mouse, int width, int height) {

    ui_->rectangle(browserRect_.x, browserRect_.y, browserRect_.w, browserRect_.h, panelBg);
    ui_->rectangle(browserRect_.x, browserRect_.y, browserRect_.w, 24.0f, titleBg);
    ui_->text(browserRect_.x + 8.0f, browserRect_.y + 2.0f, "Assets", 0.6f);
    float rowY = browserRect_.y + 30.0f;
    for (const AssetEntry& asset : assets_) {
        const orange::ui::Rect row{browserRect_.x + 8.0f, rowY, browserRect_.w - 16.0f, 22.0f};
        const bool hover = orange::ui::contains(row, mouse.x, mouse.y);
        if (hover) ui_->rectangle(row.x, row.y, row.w, row.h, rowHover);
        if (asset.name == selectedAsset_) ui_->rectangle(row.x, row.y, row.w, row.h, rowSelected);
        ui_->text(row.x + 4.0f, row.y + 2.0f, asset.name, 0.5f);
        if (hover && mouse.leftPressed) {
            selectedAsset_ = asset.name;
            draggingAsset_ = asset.name;
            draggingFromBrowser_ = true;
        }
        rowY += 26.0f;
    }
    if (draggingFromBrowser_ && mouse.leftDown) {
        ui_->text(mouse.x + 8.0f, mouse.y + 8.0f, draggingAsset_, 0.5f);
    }
    if (draggingFromBrowser_ && mouse.leftReleased) {
        if (!orange::ui::contains(browserRect_, mouse.x, mouse.y) &&
            !orange::ui::contains(projectRect_, mouse.x, mouse.y) &&
            !orange::ui::contains(animationRect_, mouse.x, mouse.y)) {
            spawnEntity(draggingAsset_, mouse.x, mouse.y);
        }
        draggingFromBrowser_ = false;
        draggingAsset_.clear();
    }

    const orange::ui::Rect& ar = animationRect_;
    ui_->rectangle(ar.x, ar.y, ar.w, ar.h, panelBg);
    ui_->rectangle(ar.x, ar.y, ar.w, 24.0f, titleBg);
    ui_->text(ar.x + 8.0f, ar.y + 2.0f, "Animacao", 0.6f);
    if (ui_->button("newclip", "Novo clip (32px)", ar.x + 8.0f, ar.y + 32.0f, ar.w - 16.0f, 32.0f)) {
        playSound("click");
        createClipFromAsset();
    }
    float clipY = ar.y + 72.0f;
    for (int i = 0; i < (int)animations_.size(); ++i) {
        const orange::ui::Rect row{ar.x + 8.0f, clipY, ar.w - 16.0f, 22.0f};
        const bool hover = orange::ui::contains(row, mouse.x, mouse.y);
        if (hover) ui_->rectangle(row.x, row.y, row.w, row.h, rowHover);
        if (i == selectedClip_) ui_->rectangle(row.x, row.y, row.w, row.h, rowSelected);
        ui_->text(row.x + 4.0f, row.y + 2.0f, animations_[i].name, 0.5f);
        if (hover && mouse.leftPressed) selectedClip_ = i;
        clipY += 26.0f;
    }
    if (ui_->button("animar", "Animar entidad.", ar.x + 8.0f, clipY + 6.0f, ar.w - 16.0f, 32.0f)) {
        playSound("click");
        if (selected_ >= 0 && selected_ < (int)entities_.size() &&
            selectedClip_ >= 0 && selectedClip_ < (int)animations_.size()) {
            entities_[selected_].animation = animations_[selectedClip_].name;
            statusMessage_ = "Animacao aplicada a entidad";
        } else {
            statusMessage_ = "Selecione entidad e clip";
        }
    }
    if (selectedClip_ >= 0 && selectedClip_ < (int)animations_.size()) {
        const orange::animation::AnimationClip& clip = animations_[selectedClip_];
        const int index = orange::animation::sampleClip(clip, previewTime_);
        if (index >= 0) {
            AssetEntry* asset = findAsset(clip.frames[index].asset);
            if (asset != nullptr) {
                const orange::animation::AnimFrame& f = clip.frames[index];
                const float u0 = (float)f.srcX / (float)asset->width;
                const float v0 = (float)f.srcY / (float)asset->height;
                const float u1 = (float)(f.srcX + f.srcW) / (float)asset->width;
                const float v1 = (float)(f.srcY + f.srcH) / (float)asset->height;
                backend_->drawTexturedRectRotated(asset->texture, ar.x + ar.w / 2.0f, ar.y + 230.0f,
                                                  f.srcW * 2.0f, f.srcH * 2.0f, 0.0f,
                                                  u0, v0, u1, v1);
            }
        }
    }

    const orange::ui::Rect& sr = superBgRect_;
    ui_->rectangle(sr.x, sr.y, sr.w, sr.h, panelBg);
    ui_->rectangle(sr.x, sr.y, sr.w, 24.0f, titleBg);
    ui_->text(sr.x + 8.0f, sr.y + 2.0f, "Super BG", 0.6f);
    float superY = sr.y + 32.0f;
    for (int i = 0; i < (int)animations_.size(); ++i) {
        const orange::ui::Rect row{sr.x + 8.0f, superY, sr.w - 16.0f, 22.0f};
        const bool hover = orange::ui::contains(row, mouse.x, mouse.y);
        if (hover) ui_->rectangle(row.x, row.y, row.w, row.h, rowHover);
        if (animations_[i].name == fx_.clipName()) ui_->rectangle(row.x, row.y, row.w, row.h, rowSelected);
        ui_->text(row.x + 4.0f, row.y + 2.0f, animations_[i].name, 0.5f);
        if (hover && mouse.leftPressed) fx_.setClip(animations_[i].name);
        superY += 26.0f;
    }
    char freezeBuffer[32];
    std::snprintf(freezeBuffer, sizeof(freezeBuffer), "Freeze: %.1fs", fx_.freezeDuration());
    ui_->text(sr.x + 8.0f, superY + 4.0f, freezeBuffer, 0.5f);
    if (ui_->button("fxminus", "-", sr.x + 8.0f, superY + 24.0f, 32.0f, 28.0f)) {
        float duration = fx_.freezeDuration() - 0.1f;
        if (duration < 0.1f) duration = 0.1f;
        fx_.setFreezeDuration(duration);
    }
    if (ui_->button("fxplus", "+", sr.x + 44.0f, superY + 24.0f, 32.0f, 28.0f)) {
        float duration = fx_.freezeDuration() + 0.1f;
        if (duration > 3.0f) duration = 3.0f;
        fx_.setFreezeDuration(duration);
    }
    if (ui_->button("fxtoggle", fx_.enabled() ? "Desativar" : "Ativar",
                    sr.x + 84.0f, superY + 24.0f, sr.w - 92.0f, 28.0f)) {
        fx_.setEnabled(!fx_.enabled());
    }
    if (ui_->button("fx.test", "Testar Super BG", sr.x + 8.0f, superY + 60.0f, sr.w - 16.0f, 32.0f)) {
        if (!playMode_) startPlaytest(width, height);
        fx_.trigger();
    }

    const orange::ui::Rect& cr = characterRect_;
    ui_->rectangle(cr.x, cr.y, cr.w, cr.h, panelBg);
    ui_->rectangle(cr.x, cr.y, cr.w, 24.0f, titleBg);
    ui_->text(cr.x + 8.0f, cr.y + 2.0f, "Personagem", 0.6f);
    if (selected_ < 0 || selected_ >= (int)entities_.size()) {
        ui_->text(cr.x + 8.0f, cr.y + 32.0f, "Selecione uma entidad", 0.5f);
    } else {
        Entity& e = entities_[selected_];
        ui_->text(cr.x + 8.0f, cr.y + 32.0f, "Golpe especial:", 0.5f);
        float cy = cr.y + 52.0f;
        for (int i = 0; i < (int)animations_.size() && i < 4; ++i) {
            const orange::ui::Rect row{cr.x + 8.0f, cy, cr.w - 16.0f, 20.0f};
            const bool hover = orange::ui::contains(row, mouse.x, mouse.y);
            if (hover) ui_->rectangle(row.x, row.y, row.w, row.h, rowHover);
            if (animations_[i].name == e.special.animation) ui_->rectangle(row.x, row.y, row.w, row.h, rowSelected);
            ui_->text(row.x + 4.0f, row.y + 2.0f, animations_[i].name, 0.5f);
            if (hover && mouse.leftPressed) e.special.animation = animations_[i].name;
            cy += 24.0f;
        }
        if (ui_->button("sp.clear", "Limpar especial", cr.x + 8.0f, cy + 2.0f, cr.w - 16.0f, 28.0f)) {
            e.special.animation = "";
            e.specialTriggered = false;
        }
        if (ui_->button("sp.ai", e.aiControlled ? "IA: On" : "IA: Off",
                        cr.x + 8.0f, cr.y + 380.0f, cr.w - 16.0f, 28.0f)) {
            e.aiControlled = !e.aiControlled;
        }
        cy += 34.0f;
        char triggerBuffer[32];
        std::snprintf(triggerBuffer, sizeof(triggerBuffer), "Trigger: %.1fs", e.special.triggerTime);
        ui_->text(cr.x + 8.0f, cy + 4.0f, triggerBuffer, 0.5f);
        if (ui_->button("sp.tminus", "-", cr.x + 8.0f, cy + 24.0f, 32.0f, 28.0f)) {
            float t = e.special.triggerTime - 0.1f;
            if (t < 0.0f) t = 0.0f;
            e.special.triggerTime = t;
        }
        if (ui_->button("sp.tplus", "+", cr.x + 44.0f, cy + 24.0f, 32.0f, 28.0f)) {
            float t = e.special.triggerTime + 0.1f;
            if (t > 5.0f) t = 5.0f;
            e.special.triggerTime = t;
        }
        if (ui_->button("sp.fminus", "BG -", cr.x + 84.0f, cy + 24.0f, 64.0f, 28.0f)) {
            float d = e.special.freezeDuration - 0.1f;
            if (d < 0.1f) d = 0.1f;
            e.special.freezeDuration = d;
        }
        if (ui_->button("sp.fplus", "BG +", cr.x + 152.0f, cy + 24.0f, 64.0f, 28.0f)) {
            float d = e.special.freezeDuration + 0.1f;
            if (d > 3.0f) d = 3.0f;
            e.special.freezeDuration = d;
        }
        cy += 58.0f;
        ui_->text(cr.x + 8.0f, cy + 4.0f, "Fundo do especial:", 0.5f);
        cy += 24.0f;
        for (int i = 0; i < (int)animations_.size() && i < 4; ++i) {
            const orange::ui::Rect row{cr.x + 8.0f, cy, cr.w - 16.0f, 20.0f};
            const bool hover = orange::ui::contains(row, mouse.x, mouse.y);
            if (hover) ui_->rectangle(row.x, row.y, row.w, row.h, rowHover);
            if (animations_[i].name == e.special.backgroundClip) ui_->rectangle(row.x, row.y, row.w, row.h, rowSelected);
            ui_->text(row.x + 4.0f, row.y + 2.0f, animations_[i].name, 0.5f);
            if (hover && mouse.leftPressed) e.special.backgroundClip = animations_[i].name;
            cy += 24.0f;
        }
    }

    ui_->rectangle(projectRect_.x, projectRect_.y, projectRect_.w, projectRect_.h, panelBg);
    ui_->rectangle(projectRect_.x, projectRect_.y, projectRect_.w, 24.0f, titleBg);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 2.0f, "Projeto", 0.6f);
    if (ui_->button("save", "Salvar", projectRect_.x + 8.0f, projectRect_.y + 32.0f, 104.0f, 32.0f)) {
        playSound("click");
        saveProject(projectPath_);
    }
    if (ui_->button("open", "Abrir", projectRect_.x + 120.0f, projectRect_.y + 32.0f, 104.0f, 32.0f)) {
        playSound("click");
        loadProject(projectPath_);
    }
    if (ui_->button(playMode_ ? "stop" : "play", playMode_ ? "Stop" : "Playtest",
                    projectRect_.x + 8.0f, projectRect_.y + 72.0f, projectRect_.w - 16.0f, 32.0f)) {
        playSound("click");
        if (playMode_) {
            stopPlaytest();
        } else {
            startPlaytest(width, height);
        }
    }
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 112.0f, statusMessage_, 0.5f);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 132.0f, "Del remove | R/F rotaciona", 0.5f);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 150.0f, "E/Q escala | arraste assets", 0.5f);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 168.0f, "Playtest: A/D move, Espaco pula", 0.5f);

    const bool overPanels = orange::ui::contains(browserRect_, mouse.x, mouse.y) ||
                            orange::ui::contains(projectRect_, mouse.x, mouse.y) ||
                            orange::ui::contains(animationRect_, mouse.x, mouse.y) ||
                            orange::ui::contains(superBgRect_, mouse.x, mouse.y) ||
                            orange::ui::contains(characterRect_, mouse.x, mouse.y);
    if (mouse.leftPressed && !overPanels && !draggingFromBrowser_ && !playMode_) {
        selected_ = -1;
        for (int i = (int)entities_.size() - 1; i >= 0; --i) {
            AssetEntry* asset = findAsset(entities_[i].asset);
            if (asset == nullptr) continue;
            const float hw = asset->width * entities_[i].scale / 2.0f;
            const float hh = asset->height * entities_[i].scale / 2.0f;
            if (mouse.x >= entities_[i].x - hw && mouse.x <= entities_[i].x + hw &&
                mouse.y >= entities_[i].y - hh && mouse.y <= entities_[i].y + hh) {
                selected_ = i;
                movingEntity_ = true;
                moveOffsetX_ = mouse.x - entities_[i].x;
                moveOffsetY_ = mouse.y - entities_[i].y;
                break;
            }
        }
    }
    if (movingEntity_ && mouse.leftDown && selected_ >= 0 && !playMode_) {
        entities_[selected_].x = mouse.x - moveOffsetX_;
        entities_[selected_].y = mouse.y - moveOffsetY_;
    }
    if (mouse.leftReleased) movingEntity_ = false;
}

void Editor::startPlaytest(int width, int height) {
    if (playMode_) return;
    if (entities_.empty()) {
        statusMessage_ = "Crie uma entidad primeiro";
        return;
    }
    playerEntity_ = (selected_ >= 0 && selected_ < (int)entities_.size()) ? selected_ : 0;

    world_ = orange::physics::createPhysicsWorld();
    world_->setGravity(orange::Vec2{0.0f, 980.0f});

    orange::physics::Body ground;
    ground.type = orange::physics::BodyType::Static;
    ground.position = orange::Vec2{(float)width / 2.0f, (float)height - 20.0f};
    ground.collider.shape = orange::physics::ShapeType::AABB;
    ground.collider.halfW = (float)width / 2.0f;
    ground.collider.halfH = 20.0f;
    world_->addBody(ground);
    groundRect_ = orange::ui::Rect{0.0f, (float)height - 40.0f, (float)width, 40.0f};

    Entity& entity = entities_[playerEntity_];
    orange::physics::Body player;
    player.type = orange::physics::BodyType::Dynamic;
    player.position = orange::Vec2{entity.x, entity.y};
    AssetEntry* asset = findAsset(entity.asset);
    player.collider.shape = orange::physics::ShapeType::AABB;
    player.collider.halfW = asset != nullptr ? std::max(8.0f, asset->width * entity.scale / 2.0f) : 16.0f;
    player.collider.halfH = asset != nullptr ? std::max(8.0f, asset->height * entity.scale / 2.0f) : 16.0f;
    player.restitution = 0.0f;
    player.friction = 0.4f;
    playerBodyId_ = world_->addBody(player);

    controller_ = new orange::physics::CharacterController(world_, playerBodyId_);
    playMode_ = true;
    statusMessage_ = "Playtest: A/D move, Espaco pula";
}

void Editor::stopPlaytest() {
    delete controller_;
    controller_ = nullptr;
    delete world_;
    world_ = nullptr;
    playerBodyId_ = -1;
    playerEntity_ = -1;
    playMode_ = false;
}

void Editor::updatePlaytest(float dt, float moveDir, bool jump) {
    if (!playMode_ || world_ == nullptr || controller_ == nullptr) return;
    fx_.update(dt);
    if (fx_.freezeActive()) return;
    controller_->move(moveDir);
    if (moveDir != 0.0f) entities_[playerEntity_].facing = moveDir > 0.0f ? 1.0f : -1.0f;
    if (jump) {
        const bool wasGrounded = world_->getBody(playerBodyId_).grounded;
        controller_->jump();
        if (wasGrounded && !world_->getBody(playerBodyId_).grounded) playSound("jump");
    }
    world_->step(dt);
    orange::physics::Body& body = world_->getBody(playerBodyId_);
    entities_[playerEntity_].x = body.position.x;
    entities_[playerEntity_].y = body.position.y;
}

}
