#include "editor/Editor.hpp"

#include "assets/Image.hpp"
#include "editor/Project.hpp"

namespace orange::editor {

namespace {
const orange::render::Color panelBg{0.13f, 0.14f, 0.17f, 1.0f};
const orange::render::Color titleBg{0.20f, 0.22f, 0.28f, 1.0f};
const orange::render::Color rowHover{0.25f, 0.27f, 0.33f, 1.0f};
const orange::render::Color gridColor{0.18f, 0.19f, 0.23f, 1.0f};
const orange::render::Color selectionColor{1.0f, 0.8f, 0.2f, 1.0f};
}

Editor::Editor(orange::render::IRenderBackend* backend, orange::ui::UI* ui)
    : backend_(backend), ui_(ui) {
}

Editor::~Editor() {
    clearAll();
}

AssetEntry* Editor::findAsset(const std::string& name) {
    for (AssetEntry& asset : assets_) {
        if (asset.name == name) return &asset;
    }
    return nullptr;
}

void Editor::clearAll() {
    for (AssetEntry& asset : assets_) {
        if (asset.texture != 0) backend_->destroyTexture(asset.texture);
    }
    assets_.clear();
    entities_.clear();
    selected_ = -1;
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
    return true;
}

void Editor::spawnEntity(const std::string& asset, float x, float y) {
    entities_.push_back(Entity{asset, x, y, 0.0f, 1.0f});
}

bool Editor::saveProject(const std::string& path) {
    ProjectData data;
    for (const AssetEntry& a : assets_) data.assets.push_back(ProjectData::AssetRecord{a.name, a.path});
    for (const Entity& e : entities_) {
        data.entities.push_back(ProjectData::EntityRecord{e.asset, e.x, e.y, e.rotation, e.scale});
    }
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
    for (const ProjectData::EntityRecord& e : data.entities) {
        if (findAsset(e.asset) == nullptr) continue;
        spawnEntity(e.asset, e.x, e.y);
        Entity& entity = entities_.back();
        entity.rotation = e.rotation;
        entity.scale = e.scale;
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

void Editor::renderScene(int width, int height) {
    for (int x = 0; x < width; x += 32) {
        backend_->drawRect((float)x, 0.0f, 1.0f, (float)height, gridColor);
    }
    for (int y = 0; y < height; y += 32) {
        backend_->drawRect(0.0f, (float)y, (float)width, 1.0f, gridColor);
    }
    for (const Entity& e : entities_) {
        AssetEntry* asset = findAsset(e.asset);
        if (asset == nullptr) continue;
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
}

void Editor::buildUI(const orange::ui::MouseState& mouse, int width, int height) {
    (void)width;
    (void)height;

    ui_->rectangle(browserRect_.x, browserRect_.y, browserRect_.w, browserRect_.h, panelBg);
    ui_->rectangle(browserRect_.x, browserRect_.y, browserRect_.w, 24.0f, titleBg);
    ui_->text(browserRect_.x + 8.0f, browserRect_.y + 2.0f, "Assets", 0.6f);
    float rowY = browserRect_.y + 30.0f;
    for (const AssetEntry& asset : assets_) {
        const orange::ui::Rect row{browserRect_.x + 8.0f, rowY, browserRect_.w - 16.0f, 22.0f};
        const bool hover = orange::ui::contains(row, mouse.x, mouse.y);
        if (hover) ui_->rectangle(row.x, row.y, row.w, row.h, rowHover);
        ui_->text(row.x + 4.0f, row.y + 2.0f, asset.name, 0.5f);
        if (hover && mouse.leftPressed) {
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
            !orange::ui::contains(projectRect_, mouse.x, mouse.y)) {
            spawnEntity(draggingAsset_, mouse.x, mouse.y);
        }
        draggingFromBrowser_ = false;
        draggingAsset_.clear();
    }

    ui_->rectangle(projectRect_.x, projectRect_.y, projectRect_.w, projectRect_.h, panelBg);
    ui_->rectangle(projectRect_.x, projectRect_.y, projectRect_.w, 24.0f, titleBg);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 2.0f, "Projeto", 0.6f);
    if (ui_->button("save", "Salvar", projectRect_.x + 8.0f, projectRect_.y + 32.0f, 104.0f, 32.0f)) {
        saveProject(projectPath_);
    }
    if (ui_->button("open", "Abrir", projectRect_.x + 120.0f, projectRect_.y + 32.0f, 104.0f, 32.0f)) {
        loadProject(projectPath_);
    }
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 74.0f, statusMessage_, 0.5f);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 96.0f, "Del remove | R/F rotaciona", 0.5f);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 116.0f, "E/Q escala | arraste assets", 0.5f);
    ui_->text(projectRect_.x + 8.0f, projectRect_.y + 136.0f, "Arraste arquivos p/ importar", 0.5f);

    const bool overPanels = orange::ui::contains(browserRect_, mouse.x, mouse.y) ||
                            orange::ui::contains(projectRect_, mouse.x, mouse.y);
    if (mouse.leftPressed && !overPanels && !draggingFromBrowser_) {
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
    if (movingEntity_ && mouse.leftDown && selected_ >= 0) {
        entities_[selected_].x = mouse.x - moveOffsetX_;
        entities_[selected_].y = mouse.y - moveOffsetY_;
    }
    if (mouse.leftReleased) movingEntity_ = false;
}

}
