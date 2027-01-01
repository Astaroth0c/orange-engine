cmake_minimum_required(VERSION 3.20)
project(OrangeEngine VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip
)
FetchContent_MakeAvailable(glfw)

if(NOT EXISTS ${CMAKE_BINARY_DIR}/deps/stb_truetype.h)
    file(DOWNLOAD
        https://raw.githubusercontent.com/nothings/stb/master/stb_truetype.h
        ${CMAKE_BINARY_DIR}/deps/stb_truetype.h
    )
endif()

add_subdirectory(src)
