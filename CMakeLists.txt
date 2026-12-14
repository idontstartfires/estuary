cmake_minimum_required(VERSION 3.20)
project(Estuary LANGUAGES CXX)

find_package(Vulkan REQUIRED)
find_package(SDL2 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(fmt CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

add_executable(estuary
    src/main.cpp
    src/engine/app.cpp
    src/engine/render/buffer.cpp
    src/engine/render/debug.cpp
    src/engine/render/device.cpp
    src/engine/render/geometry.cpp
    src/engine/render/image.cpp
    src/engine/render/pipeline.cpp
    src/engine/render/renderer.cpp
    src/engine/render/swapchain.cpp
    src/log/console.cpp
    src/systems/name.cpp
)
target_compile_features(estuary PRIVATE cxx_std_20)
target_include_directories(estuary PRIVATE src vendor)
target_link_libraries(estuary PRIVATE
    Vulkan::Vulkan SDL2::SDL2 glm::glm fmt::fmt spdlog::spdlog
)
