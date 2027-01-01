#include "assets/Image.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#ifdef ORANGE_WITH_OPENCV
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#endif

namespace orange::assets {

bool loadImage(const std::string& path, Image& out, std::string& error) {
#ifdef ORANGE_WITH_OPENCV
    cv::Mat mat = cv::imread(path, cv::IMREAD_UNCHANGED);
    if (!mat.empty()) {
        cv::Mat converted;
        if (mat.channels() == 4) {
            converted = mat;
        } else if (mat.channels() == 3) {
            cv::cvtColor(mat, converted, cv::COLOR_BGR2RGBA);
        } else if (mat.channels() == 1) {
            cv::cvtColor(mat, converted, cv::COLOR_GRAY2RGBA);
        } else {
            error = "OpenCV: quantidade de canais nao suportada";
            return false;
        }
        if (converted.depth() != CV_8U) converted.convertTo(converted, CV_8U);
        out.width = converted.cols;
        out.height = converted.rows;
        out.rgba.assign(converted.data, converted.data + converted.total() * 4);
        return true;
    }
#endif

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (data == nullptr) {
        error = stbi_failure_reason();
        return false;
    }
    out.width = width;
    out.height = height;
    out.rgba.assign(data, data + (size_t)width * height * 4);
    stbi_image_free(data);
    return true;
}

bool savePNG(const std::string& path, const Image& image) {
    if (image.width <= 0 || image.height <= 0) return false;
    return stbi_write_png(path.c_str(), image.width, image.height, 4,
                          image.rgba.data(), image.width * 4) != 0;
}

}
