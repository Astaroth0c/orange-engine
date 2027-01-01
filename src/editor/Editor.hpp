#pragma once

#include "render/RenderBackend.hpp"
#include "ui/UI.hpp"

#include <string>
#include <vector>

namespace orange::editor {

enum class EditorAction {
    DeleteSelected,
    RotateCW,
    RotateCCW,
    ScaleUp,
    ScaleDown,
};

struct AssetEntry {
    std::string name;
    std::string path;
    int width = 0;
    int height = 0;
    orange::render::TextureHandle texture = 0;
};

struct Entity {
    std::string asset;
    float x = 0.0f;
    float y = 0.0f;
    float rotation = 0.0f;
    float scale = 1.0f;
};

class Editor {
public:
    Editor(orange::render::IRenderBackend* backend, orange::ui::UI* ui);
    ~Editor();

    bool importAsset(const std::string& filePath);
    void spawnEntity(const std::string& asset, float x, float y);
    bool saveProject(const std::string& path);
    bool loadProject(const std::string& path);

    void handleFilesDropped(const std::vector<std::string>& files, float x, float y);
    void buildUI(const orange::ui::MouseState& mouse, int width, int height);
    void renderScene(int width, int height);
    void onAction(EditorAction action);

    std::vector<Entity>& entities() { return entities_; }
    const std::vector<Entity>& entities() const { return entities_; }
    const std::vector<AssetEntry>& assets() const { return assets_; }

private:
    AssetEntry* findAsset(const std::string& name);
    void clearAll();

    orange::render::IRenderBackend* backend_;
    orange::ui::UI* ui_;
    std::vector<AssetEntry> assets_;
    std::vector<Entity> entities_;
    int selected_ = -1;
    bool movingEntity_ = false;
    float moveOffsetX_ = 0.0f;
    float moveOffsetY_ = 0.0f;
    std::string draggingAsset_;
    bool draggingFromBrowser_ = false;
    orange::ui::Rect browserRect_{16.0f, 16.0f, 240.0f, 300.0f};
    orange::ui::Rect projectRect_{16.0f, 328.0f, 240.0f, 180.0f};
    std::string projectPath_ = "meu_projeto.orangeproject";
    std::string statusMessage_;
};

}
