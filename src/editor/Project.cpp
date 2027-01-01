#include "editor/Project.hpp"

#include <nlohmann/json.hpp>

#include <fstream>

namespace orange::editor {

bool saveProjectFile(const std::string& path, const ProjectData& data, std::string& error) {
    nlohmann::json j;
    j["assets"] = nlohmann::json::array();
    j["entities"] = nlohmann::json::array();
    j["animations"] = nlohmann::json::array();
    for (const ProjectData::AssetRecord& a : data.assets) {
        j["assets"].push_back({{"name", a.name}, {"path", a.path}});
    }
    for (const ProjectData::EntityRecord& e : data.entities) {
        j["entities"].push_back({{"asset", e.asset}, {"x", e.x}, {"y", e.y},
                                 {"rotation", e.rotation}, {"scale", e.scale},
                                 {"animation", e.animation},
                                 {"special", {{"animation", e.special.animation},
                                              {"triggerTime", e.special.triggerTime},
                                              {"backgroundClip", e.special.backgroundClip},
                                              {"freezeDuration", e.special.freezeDuration}}},
                                 {"health", e.health},
                                 {"aiControlled", e.aiControlled}});
    }
    for (const orange::animation::AnimationClip& clip : data.animations) {
        nlohmann::json frames = nlohmann::json::array();
        for (const orange::animation::AnimFrame& f : clip.frames) {
            frames.push_back({{"asset", f.asset}, {"srcX", f.srcX}, {"srcY", f.srcY},
                              {"srcW", f.srcW}, {"srcH", f.srcH}, {"duration", f.duration}});
        }
        j["animations"].push_back({{"name", clip.name}, {"loop", clip.loop}, {"frames", frames}});
    }
    j["superBackground"] = {{"clip", data.superBackground.clip},
                            {"freezeDuration", data.superBackground.freezeDuration},
                            {"enabled", data.superBackground.enabled}};
    std::ofstream file(path);
    if (!file) {
        error = "Nao foi possivel salvar o projeto: " + path;
        return false;
    }
    file << j.dump(2);
    return true;
}

bool loadProjectFile(const std::string& path, ProjectData& out, std::string& error) {
    std::ifstream file(path);
    if (!file) {
        error = "Projeto nao encontrado: " + path;
        return false;
    }
    try {
        const nlohmann::json j = nlohmann::json::parse(file);
        out = ProjectData{};
        for (const auto& a : j["assets"]) {
            out.assets.push_back(ProjectData::AssetRecord{
                a["name"].get<std::string>(), a["path"].get<std::string>()});
        }
        for (const auto& e : j["entities"]) {
            ProjectData::EntityRecord record{
                e["asset"].get<std::string>(),
                e["x"].get<float>(), e["y"].get<float>(),
                e["rotation"].get<float>(), e["scale"].get<float>(),
                e.value("animation", std::string())};
            if (e.contains("special")) {
                const auto& s = e["special"];
                record.special.animation = s["animation"].get<std::string>();
                record.special.triggerTime = s["triggerTime"].get<float>();
                record.special.backgroundClip = s["backgroundClip"].get<std::string>();
                record.special.freezeDuration = s["freezeDuration"].get<float>();
            }
            record.health = e.value("health", 100);
            record.aiControlled = e.value("aiControlled", false);
            out.entities.push_back(record);
        }
        for (const auto& clip : j["animations"]) {
            orange::animation::AnimationClip animation;
            animation.name = clip["name"].get<std::string>();
            animation.loop = clip["loop"].get<bool>();
            for (const auto& f : clip["frames"]) {
                animation.frames.push_back(orange::animation::AnimFrame{
                    f["asset"].get<std::string>(),
                    f["srcX"].get<int>(), f["srcY"].get<int>(),
                    f["srcW"].get<int>(), f["srcH"].get<int>(),
                    f["duration"].get<float>()});
            }
            out.animations.push_back(animation);
        }
        if (j.contains("superBackground")) {
            const auto& sb = j["superBackground"];
            out.superBackground.clip = sb["clip"].get<std::string>();
            out.superBackground.freezeDuration = sb["freezeDuration"].get<float>();
            out.superBackground.enabled = sb["enabled"].get<bool>();
        }
        return true;
    } catch (const std::exception& ex) {
        error = std::string("JSON invalido: ") + ex.what();
        return false;
    }
}

}
