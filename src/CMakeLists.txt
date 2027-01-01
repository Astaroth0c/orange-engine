add_library(orange_core core/Log.cpp)
target_include_directories(orange_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(orange_engine app/main.cpp)
target_link_libraries(orange_engine PRIVATE orange_core glfw)
