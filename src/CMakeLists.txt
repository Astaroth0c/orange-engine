add_library(orange_core core/Log.cpp)
target_include_directories(orange_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(orange_render render/gl/OpenGLBackend.cpp)
target_include_directories(orange_render PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orange_render PUBLIC orange_core glfw)

add_library(orange_ui ui/UI.cpp ui/Font.cpp)
target_include_directories(orange_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(orange_ui PRIVATE ${CMAKE_BINARY_DIR}/deps)
target_link_libraries(orange_ui PUBLIC orange_render)

add_library(orange_assets assets/Image.cpp assets/Sprite.cpp assets/Atlas.cpp)
target_include_directories(orange_assets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(orange_assets PRIVATE ${CMAKE_BINARY_DIR}/deps)
target_link_libraries(orange_assets PUBLIC orange_render)

add_library(orange_animation animation/Animation.cpp)
target_include_directories(orange_animation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(orange_physics physics/Physics.cpp physics/CharacterController.cpp)
target_include_directories(orange_physics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orange_physics PUBLIC orange_core)

add_library(orange_audio audio/Audio.cpp)
target_include_directories(orange_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(orange_audio PRIVATE ${CMAKE_BINARY_DIR}/deps)
if(UNIX)
    target_link_libraries(orange_audio PRIVATE ${CMAKE_DL_LIBS} pthread m)
endif()

add_library(orange_fx fx/FX.cpp)
target_include_directories(orange_fx PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(orange_editor editor/Editor.cpp editor/Project.cpp)
target_include_directories(orange_editor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(orange_editor PRIVATE ${CMAKE_BINARY_DIR}/deps)
target_link_libraries(orange_editor PUBLIC orange_assets orange_ui orange_animation orange_physics orange_audio orange_updater orange_fx)

if(ORANGE_WITH_OPENCV)
    find_package(OpenCV REQUIRED COMPONENTS imgcodecs imgproc)
    target_compile_definitions(orange_assets PRIVATE ORANGE_WITH_OPENCV)
    target_include_directories(orange_assets PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(orange_assets PRIVATE ${OpenCV_LIBS})
endif()

add_library(orange_updater updater/Updater.cpp)
target_include_directories(orange_updater PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(orange_updater PRIVATE ${CMAKE_BINARY_DIR}/deps)

add_executable(orange_engine app/main.cpp)
target_link_libraries(orange_engine PRIVATE orange_core orange_render orange_ui orange_assets orange_editor orange_audio orange_updater glfw)
