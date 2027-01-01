#include "editor/Project.hpp"

#include <nlohmann/json.hpp>

#include <fstream>

namespace orange::editor {

bool saveProjectFile(const std::string& path, const ProjectData& data, std::string& error) {
    nlohmann::json j;
    j["assets"] = nlohmann::json::array();
    j["entities"] = nlohmann::json::array();
    for (const ProjectData::AssetRecord& a : data.assets) {
        j["assets"].push_back({{"name", a.name}, {"path", a.path}});
    }
    for (const ProjectData::EntityRecord& e : data.entities) {
        j["entities"].push_back({{"asset", e.asset}, {"x", e.x}, {"y", e.y},
                                 {"rotation", e.rotation}, {"scale", e.scale}});
    }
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
            out.entities.push_back(ProjectData::EntityRecord{
                e["asset"].get<std::string>(),
                e["x"].get<float>(), e["y"].get<float>(),
                e["rotation"].get<float>(), e["scale"].get<float>()});
        }
        return true;
    } catch (const std::exception& ex) {
        error = std::string("JSON invalido: ") + ex.what();
        return false;
    }
}

}
