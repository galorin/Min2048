cmake_minimum_required(VERSION 3.25)
project(min_2048 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
#option(ENABLE_COVERAGE "Enable LLVM source-based code coverage" OFF)

# Shared warning flags for all project targets
#add_library(project_options INTERFACE)
#target_compile_options(project_options INTERFACE
#    -Wall
#    -Wextra
#    -Wpedantic
#)

#if(ENABLE_SANITIZERS)
#    target_compile_options(project_options INTERFACE
#        -fsanitize=address,undefined
#        -fno-omit-frame-pointer
#    )
#    target_link_options(project_options INTERFACE
#        -fsanitize=address,undefined
#    )
#endif()

#if(ENABLE_COVERAGE)
#    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
#        target_compile_options(project_options INTERFACE
#            -fprofile-instr-generate
#            -fcoverage-mapping
#        )
#        target_link_options(project_options INTERFACE
#            -fprofile-instr-generate
#            -fcoverage-mapping
#        )
#    else()
#        message(FATAL_ERROR "ENABLE_COVERAGE requires Clang (use the 'coverage' preset)")
#    endif()
#endif()

# Core engine library (zero UI dependencies)
add_library(min2048_core STATIC
    src/grid.cpp
)
target_include_directories(min2048_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
#target_link_libraries(min2048_core PUBLIC project_options)

# CLI executable
add_executable(Min2048
    src/main.cpp
)
target_link_libraries(Min2048 PRIVATE
    min2048_core
#    project_options
)

# Unit and property-based tests
#include(CTest)
#if(BUILD_TESTING)
#    include(FetchContent)
#    FetchContent_Declare(
#        Catch2
#        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
#        GIT_TAG v3.7.1
#    )
#    FetchContent_MakeAvailable(Catch2)
#
#    add_executable(min2048_tests
#        tests/test_grid.cpp
#    )
#    target_link_libraries(min2048_tests PRIVATE
#        min2048_core
#        project_options
#        Catch2::Catch2WithMain
#    )

#    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
#    include(Catch)
#    catch_discover_tests(min2048_tests)
#endif()
