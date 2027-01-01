cmake_minimum_required(VERSION 3.16)
project(Isabell VERSION 1.0.0 LANGUAGES C)

find_library(ISABELL_VULKAN_LOADER NAMES vulkan vulkan-1 libvulkan.so.1)
if(NOT ISABELL_VULKAN_LOADER)
    message(FATAL_ERROR "Vulkan loader not found. Install the Vulkan runtime or set ISABELL_VULKAN_LOADER.")
endif()

add_library(isabell STATIC isabell_runtime.c)
target_include_directories(isabell PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(isabell PUBLIC c_std_11)
target_link_libraries(isabell PUBLIC "${ISABELL_VULKAN_LOADER}")
add_library(Isabell::Isabell ALIAS isabell)

option(ISABELL_BUILD_EXAMPLE "Build the adapter enumeration example" ON)
if(ISABELL_BUILD_EXAMPLE)
    add_executable(isabell_example example.c)
    target_link_libraries(isabell_example PRIVATE Isabell::Isabell)
endif()
