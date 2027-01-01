#pragma once

#include "animation/Animation.hpp"
#include "editor/SpecialMove.hpp"
#include "fx/FX.hpp"

#include <string>
#include <vector>

namespace orange::editor {

struct ProjectData {
    struct AssetRecord {
        std::string name;
        std::string path;
    };
    struct EntityRecord {
        std::string asset;
        float x = 0.0f;
        float y = 0.0f;
        float rotation = 0.0f;
        float scale = 1.0f;
        std::string animation;
        SpecialMove special;
        int health = 100;
        bool aiControlled = false;
    };
    std::vector<AssetRecord> assets;
    std::vector<EntityRecord> entities;
    std::vector<orange::animation::AnimationClip> animations;
    orange::fx::SuperBackgroundConfig superBackground;
};

bool saveProjectFile(const std::string& path, const ProjectData& data, std::string& error);
bool loadProjectFile(const std::string& path, ProjectData& out, std::string& error);

}
