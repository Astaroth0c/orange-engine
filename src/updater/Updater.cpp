#include "updater/Updater.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

namespace orange::updater {

namespace {

uint32_t rotateRight(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

void sha256Transform(uint32_t* state, const unsigned char* block) {
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
    };
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = ((uint32_t)block[i * 4] << 24) | ((uint32_t)block[i * 4 + 1] << 16) |
               ((uint32_t)block[i * 4 + 2] << 8) | (uint32_t)block[i * 4 + 3];
    }
    for (int i = 16; i < 64; ++i) {
        const uint32_t s0 = rotateRight(w[i - 15], 7) ^ rotateRight(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const uint32_t s1 = rotateRight(w[i - 2], 17) ^ rotateRight(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t e = state[4];
    uint32_t f = state[5];
    uint32_t g = state[6];
    uint32_t h = state[7];
    for (int i = 0; i < 64; ++i) {
        const uint32_t s1 = rotateRight(e, 6) ^ rotateRight(e, 11) ^ rotateRight(e, 25);
        const uint32_t ch = (e & f) ^ (~e & g);
        const uint32_t temp1 = h + s1 + ch + K[i] + w[i];
        const uint32_t s0 = rotateRight(a, 2) ^ rotateRight(a, 13) ^ rotateRight(a, 22);
        const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t temp2 = s0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

std::string sha256Hex(const unsigned char* data, size_t len) {
    uint32_t state[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                         0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    size_t offset = 0;
    while (offset + 64 <= len) {
        sha256Transform(state, data + offset);
        offset += 64;
    }
    unsigned char tail[128] = {};
    const size_t remaining = len - offset;
    if (remaining > 0) std::memcpy(tail, data + offset, remaining);
    tail[remaining] = 0x80;
    const size_t tailLen = remaining < 56 ? 64 : 128;
    const uint64_t bitLength = (uint64_t)len * 8;
    for (int i = 0; i < 8; ++i) {
        tail[tailLen - 1 - i] = (unsigned char)(bitLength >> (i * 8));
    }
    sha256Transform(state, tail);
    if (tailLen == 128) sha256Transform(state, tail + 64);
    std::string result;
    for (int i = 0; i < 8; ++i) {
        char buffer[9];
        std::snprintf(buffer, sizeof(buffer), "%08x", state[i]);
        result += buffer;
    }
    return result;
}

bool fileExists(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    return file.good();
}

}

int compareVersion(const std::string& a, const std::string& b) {
    auto parse = [](const std::string& version) {
        std::vector<int> parts;
        size_t start = 0;
        while (start <= version.size()) {
            const size_t dot = version.find('.', start);
            const std::string part = version.substr(start, dot == std::string::npos
                ? std::string::npos : dot - start);
            parts.push_back(part.empty() ? 0 : std::atoi(part.c_str()));
            if (dot == std::string::npos) break;
            start = dot + 1;
        }
        return parts;
    };
    const std::vector<int> pa = parse(a);
    const std::vector<int> pb = parse(b);
    const size_t count = std::max(pa.size(), pb.size());
    for (size_t i = 0; i < count; ++i) {
        const int x = i < pa.size() ? pa[i] : 0;
        const int y = i < pb.size() ? pb[i] : 0;
        if (x != y) return x < y ? -1 : 1;
    }
    return 0;
}

bool parseManifest(const std::string& json, ReleaseInfo& out, std::string& error) {
    try {
        const nlohmann::json j = nlohmann::json::parse(json);
        out.version = j["version"].get<std::string>();
        out.url = j["url"].get<std::string>();
        out.sha256 = j["sha256"].get<std::string>();
        return true;
    } catch (const std::exception& ex) {
        error = std::string("manifest invalido: ") + ex.what();
        return false;
    }
}

UpdatePlan planUpdate(const std::string& currentVersion, const std::string& manifestJson,
                      std::string& error) {
    UpdatePlan plan;
    ReleaseInfo release;
    if (!parseManifest(manifestJson, release, error)) return plan;
    plan.release = release;
    plan.available = compareVersion(currentVersion, release.version) < 0;
    return plan;
}

std::string sha256File(const std::string& path, std::string& error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "nao foi possivel ler: " + path;
        return "";
    }
    const std::vector<unsigned char> data((std::istreambuf_iterator<char>(file)),
                                          std::istreambuf_iterator<char>());
    return sha256Hex(data.data(), data.size());
}

bool validateSha256File(const std::string& path, const std::string& expectedHex,
                        std::string& error) {
    const std::string actual = sha256File(path, error);
    if (actual.empty()) return false;
    std::string expected = expectedHex;
    std::transform(expected.begin(), expected.end(), expected.begin(), ::tolower);
    if (actual != expected) {
        error = "checksum nao confere para: " + path;
        return false;
    }
    return true;
}

bool applyUpdate(const std::string& stagedFile, const std::string& targetFile,
                 const std::string& expectedSha256, std::string& error) {
    if (!validateSha256File(stagedFile, expectedSha256, error)) return false;
    if (fileExists(targetFile)) {
        const std::string backup = targetFile + ".bak";
        if (std::rename(targetFile.c_str(), backup.c_str()) != 0) {
            error = "falha ao criar backup do executavel";
            return false;
        }
    }
    if (std::rename(stagedFile.c_str(), targetFile.c_str()) != 0) {
        error = "falha ao aplicar o update";
        return false;
    }
    return true;
}

bool downloadFile(const std::string& url, const std::string& dest, std::string& error) {
    const std::string command = "curl -fsSL \"" + url + "\" -o \"" + dest + "\"";
    if (std::system(command.c_str()) != 0) {
        error = "falha no download: " + url;
        return false;
    }
    return true;
}

}
