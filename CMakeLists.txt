cmake_minimum_required(VERSION 3.16)
project(bitonic_sort CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Source files
file(GLOB SOURCES "src/*.cpp")

add_executable(bitonic_sort ${SOURCES})

# Include src/ for local headers
target_include_directories(bitonic_sort PRIVATE src)

# Compile definitions
target_compile_definitions(bitonic_sort PRIVATE PLATFORM_DESKTOP _DEFAULT_SOURCE)
target_compile_options(bitonic_sort PRIVATE -Wall -Wno-missing-braces)

# Find raylib
find_package(raylib QUIET)

if(raylib_FOUND)
    message(STATUS "raylib found via find_package")
    target_link_libraries(bitonic_sort PRIVATE raylib)
else()
    message(STATUS "raylib not found via find_package, using manual path /usr/local")
    target_include_directories(bitonic_sort PRIVATE /usr/local/include)
    find_library(RAYLIB_LIB NAMES raylib PATHS /usr/local/lib /usr/lib REQUIRED)
    target_link_libraries(bitonic_sort PRIVATE ${RAYLIB_LIB})
endif()

# Linux system libraries required by raylib
if(UNIX AND NOT APPLE)
    target_link_libraries(bitonic_sort PRIVATE GL m pthread dl rt X11)
endif()

# Note: run from the project root so the 'assests' folder is found at runtime.
