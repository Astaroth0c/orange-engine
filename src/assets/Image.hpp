#pragma once

#include <string>
#include <vector>

namespace orange::assets {

struct Image {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> rgba;
};

bool loadImage(const std::string& path, Image& out, std::string& error);
bool savePNG(const std::string& path, const Image& image);

}
