#pragma once

#include <string>

namespace orange::updater {

struct ReleaseInfo {
    std::string version;
    std::string url;
    std::string sha256;
};

struct UpdatePlan {
    bool available = false;
    ReleaseInfo release;
};

int compareVersion(const std::string& a, const std::string& b);
bool parseManifest(const std::string& json, ReleaseInfo& out, std::string& error);
UpdatePlan planUpdate(const std::string& currentVersion, const std::string& manifestJson,
                      std::string& error);
std::string sha256File(const std::string& path, std::string& error);
bool validateSha256File(const std::string& path, const std::string& expectedHex,
                        std::string& error);
bool applyUpdate(const std::string& stagedFile, const std::string& targetFile,
                 const std::string& expectedSha256, std::string& error);
bool downloadFile(const std::string& url, const std::string& dest, std::string& error);

}
