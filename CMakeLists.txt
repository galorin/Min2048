cmake_minimum_required(VERSION 3.25)
project(min_2048 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_BUILD_TYPE Debug)
set(EXECUTABLE_OUTPUT_PATH "../bin")
# Instructs CMake to emit compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# List your engine sources here
add_executable(min2048
    src/main.cpp
#    src/grid.cpp
)

target_compile_options(min2048 PRIVATE
    -g
    -Wall
    -Wextra
    -Wpedantic
)
