cmake_minimum_required(VERSION 3.10)
project(vkcompute)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_C_STANDARD 23)

add_executable(app
    src/main.cpp
)

target_include_directories(app PRIVATE
    includes
)

list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
find_package(Vulkan REQUIRED COMPONENTS volk)
find_package(SDL3 REQUIRED)

target_link_libraries(app
    SDL3::SDL3
    Vulkan::Vulkan
    Vulkan::volk
)
