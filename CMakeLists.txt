cmake_minimum_required(VERSION 3.23)

project(test-sdl3 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)
find_package(volk REQUIRED)
find_package(SDL3 REQUIRED)

add_executable(test-sdl3)

target_sources(test-sdl3
    PRIVATE
        src/Application.c
        src/cgltf.c
        src/main.c

    PRIVATE
        FILE_SET HEADERS
        BASE_DIRS
            include
        FILES
            include/test_sdl3/Application.h
            include/cgltf.h
)

target_link_libraries(test-sdl3 PRIVATE
    m
    Vulkan::Vulkan
    volk::volk
    SDL3::SDL3
)

target_compile_options(test-sdl3 PRIVATE -Wall -Wextra -Wpedantic)
