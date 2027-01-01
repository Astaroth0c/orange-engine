cmake_minimum_required(VERSION 3.20)
project(OrangeEngine VERSION 0.13.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ORANGE_WITH_OPENCV "Formatos extras de imagem via OpenCV" OFF)

include(FetchContent)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.zip
)
FetchContent_MakeAvailable(glfw)

foreach(header stb_truetype.h stb_image.h stb_image_write.h)
    if(NOT EXISTS ${CMAKE_BINARY_DIR}/deps/${header})
        file(DOWNLOAD
            https://raw.githubusercontent.com/nothings/stb/master/${header}
            ${CMAKE_BINARY_DIR}/deps/${header}
        )
    endif()
endforeach()

if(NOT EXISTS ${CMAKE_BINARY_DIR}/deps/nlohmann/json.hpp)
    execute_process(COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/deps/nlohmann)
    file(DOWNLOAD
        https://raw.githubusercontent.com/nlohmann/json/develop/single_include/nlohmann/json.hpp
        ${CMAKE_BINARY_DIR}/deps/nlohmann/json.hpp
    )
endif()

if(NOT EXISTS ${CMAKE_BINARY_DIR}/deps/miniaudio.h)
    file(DOWNLOAD
        https://raw.githubusercontent.com/mackron/miniaudio/master/miniaudio.h
        ${CMAKE_BINARY_DIR}/deps/miniaudio.h
    )
endif()

add_subdirectory(src)
