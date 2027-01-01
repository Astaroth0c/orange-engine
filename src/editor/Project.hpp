#pragma once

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
    };
    std::vector<AssetRecord> assets;
    std::vector<EntityRecord> entities;
};

bool saveProjectFile(const std::string& path, const ProjectData& data, std::string& error);
bool loadProjectFile(const std::string& path, ProjectData& out, std::string& error);

}
