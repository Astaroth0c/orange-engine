add_library(orange_core core/Log.cpp)
target_include_directories(orange_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(orange_render render/gl/OpenGLBackend.cpp)
target_include_directories(orange_render PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(orange_render PUBLIC orange_core glfw)

add_library(orange_ui ui/UI.cpp ui/Font.cpp)
target_include_directories(orange_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(orange_ui PRIVATE ${CMAKE_BINARY_DIR}/deps)
target_link_libraries(orange_ui PUBLIC orange_render)

add_executable(orange_engine app/main.cpp)
target_link_libraries(orange_engine PRIVATE orange_core orange_render orange_ui glfw)
