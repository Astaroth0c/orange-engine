#pragma once

#include "animation/Animation.hpp"
#include "audio/Audio.hpp"
#include "editor/SpecialMove.hpp"
#include "fx/FX.hpp"
#include "physics/CharacterController.hpp"
#include "physics/Physics.hpp"
#include "render/RenderBackend.hpp"
#include "ui/UI.hpp"

#include <map>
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
    std::string animation;
    float animTime = 0.0f;
    SpecialMove special;
    bool specialTriggered = false;
    int health = 100;
    float hitstunTime = 0.0f;
    float attackTime = -1.0f;
    bool attackHitDone = false;
    float facing = 1.0f;
    bool aiControlled = false;
    float aiCooldown = 0.0f;
};

class Editor {
public:
    Editor(orange::render::IRenderBackend* backend, orange::ui::UI* ui);
    ~Editor();

    bool importAsset(const std::string& filePath);
    void spawnEntity(const std::string& asset, float x, float y);
    bool saveProject(const std::string& path);
    bool loadProject(const std::string& path);

    void addAnimation(const orange::animation::AnimationClip& clip);
    void createClipFromAsset();

    void handleFilesDropped(const std::vector<std::string>& files, float x, float y);
    void buildUI(const orange::ui::MouseState& mouse, int width, int height);
    void renderScene(int width, int height, float dt);
    void onAction(EditorAction action);

    bool playMode() const { return playMode_; }
    void startPlaytest(int width, int height);
    void stopPlaytest();
    void updatePlaytest(float dt, float moveDir, bool jump);
    void setAudioEngine(orange::audio::IAudioEngine* audio) { audio_ = audio; }
    void performAttack(int entityIndex);
    void performPlayerAttack();
    void updateCombat(float dt);
    void updateAI(float dt);
    void triggerSuperBackground() { fx_.trigger(); }
    void triggerSuperBackgroundEnd() { fx_.triggerEnd(); }
    orange::fx::SuperBackgroundSystem& fx() { return fx_; }
    const orange::fx::SuperBackgroundSystem& fx() const { return fx_; }

    std::vector<Entity>& entities() { return entities_; }
    const std::vector<Entity>& entities() const { return entities_; }
    const std::vector<AssetEntry>& assets() const { return assets_; }
    const std::vector<orange::animation::AnimationClip>& animations() const { return animations_; }

private:
    AssetEntry* findAsset(const std::string& name);
    orange::animation::AnimationClip* findClip(const std::string& name);
    void clearAll();
    void playSound(const std::string& name);
    void checkSpecialTrigger(Entity& e);
    void drawEntityFrame(AssetEntry* asset, const orange::animation::AnimFrame& frame,
                         const Entity& entity);

    orange::render::IRenderBackend* backend_;
    orange::ui::UI* ui_;
    orange::audio::IAudioEngine* audio_ = nullptr;
    std::map<std::string, orange::audio::SoundHandle> sounds_;
    orange::fx::SuperBackgroundSystem fx_;
    std::vector<AssetEntry> assets_;
    std::vector<Entity> entities_;
    std::vector<orange::animation::AnimationClip> animations_;
    int selected_ = -1;
    std::string selectedAsset_;
    int selectedClip_ = -1;
    bool movingEntity_ = false;
    float moveOffsetX_ = 0.0f;
    float moveOffsetY_ = 0.0f;
    std::string draggingAsset_;
    bool draggingFromBrowser_ = false;
    float previewTime_ = 0.0f;
    bool previewPlaying_ = true;
    bool playMode_ = false;
    orange::physics::IPhysicsWorld* world_ = nullptr;
    orange::physics::CharacterController* controller_ = nullptr;
    int playerBodyId_ = -1;
    int playerEntity_ = -1;
    orange::ui::Rect groundRect_;
    orange::ui::Rect browserRect_{16.0f, 16.0f, 240.0f, 300.0f};
    orange::ui::Rect animationRect_{268.0f, 16.0f, 240.0f, 300.0f};
    orange::ui::Rect superBgRect_{520.0f, 16.0f, 240.0f, 300.0f};
    orange::ui::Rect characterRect_{772.0f, 16.0f, 240.0f, 420.0f};
    orange::ui::Rect projectRect_{16.0f, 328.0f, 240.0f, 200.0f};
    std::string projectPath_ = "meu_projeto.orangeproject";
    std::string statusMessage_;
};

}
