#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "core/Log.hpp"

int main() {
    orange::log(orange::LogLevel::Info, "Orange Engine 0.1.0");

    if (glfwInit() != GLFW_TRUE) {
        orange::log(orange::LogLevel::Error, "Failed to initialize glfw");
        return 1;
    }

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Orange Engine", nullptr, nullptr);
    if (window == nullptr) {
        orange::log(orange::LogLevel::Error, "Failed to create window");
        glfwTerminate();
        return 1;
    }

    while (glfwWindowShouldClose(window) == GLFW_FALSE) {
        glfwWaitEventsTimeout(0.016);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
