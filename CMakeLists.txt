cmake_minimum_required(VERSION 3.25)
project(min_2048 LANGUAGES CXX)

include(GenerateExportHeader)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(ENABLE_COVERAGE "Enable LLVM source-based code coverage" OFF)

# Shared warning flags for all project targets
add_library(project_options INTERFACE)
target_compile_options(project_options INTERFACE
    -Wall
    -Wextra
    -Wpedantic
)

#if(ENABLE_SANITIZERS)
#    target_compile_options(project_options INTERFACE
#        -fsanitize=address,undefined
#        -fno-omit-frame-pointer
#    )
#    target_link_options(project_options INTERFACE
#        -fsanitize=address,undefined
#    )
#endif()

add_library(project_options INTERFACE)
target_compile_features(project_options INTERFACE cxx_std_23)
target_compile_options(project_options INTERFACE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

# Core engine library (zero UI dependencies)
add_library(min2048_core SHARED
    src/grid.cpp
)

generate_export_header(min2048_core
    EXPORT_FILE_NAME ${CMAKE_CURRENT_BINARY_DIR}/include/min2048/min2048_core_export.h
)

target_include_directories(min2048_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_BINARY_DIR}/include
)

target_link_libraries(min2048_core PUBLIC
    project_options
)

# CLI executable
add_executable(Min2048_cli
    cli/cli.cpp
)
target_link_libraries(Min2048_cli PRIVATE
    min2048_core
    project_options
)

if(ENABLE_COVERAGE)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(project_options INTERFACE
            -fprofile-instr-generate
            -fcoverage-mapping
        )
        target_link_options(project_options INTERFACE
            -fprofile-instr-generate
            -fcoverage-mapping
        )

        find_program(LLVM_PROFDATA_EXECUTABLE NAMES llvm-profdata)
        find_program(LLVM_COV_EXECUTABLE NAMES llvm-cov)

        if(LLVM_PROFDATA_EXECUTABLE AND LLVM_COV_EXECUTABLE)
            set(PROFRAW_GLOB "${CMAKE_BINARY_DIR}/*.profraw")
            set(PROFDATA_FILE "${CMAKE_BINARY_DIR}/min2048.profdata")
            set(COV_HTML_DIR "${CMAKE_BINARY_DIR}/coverage-html")

            add_custom_target(coverage
                COMMAND ${CMAKE_COMMAND} -E rm -f "${PROFDATA_FILE}"
                COMMAND /bin/sh -c "set -e; files=$(ls ${PROFRAW_GLOB} 2>/dev/null || true); if [ -z \"$files\" ]; then echo 'No .profraw files found in ${CMAKE_BINARY_DIR}. Run the instrumented binary first.'; exit 1; fi; \"${LLVM_PROFDATA_EXECUTABLE}\" merge -sparse $files -o \"${PROFDATA_FILE}\""
                COMMAND "${LLVM_COV_EXECUTABLE}" report
                    "$<TARGET_FILE:Min2048_cli>"
                    "-object=$<TARGET_FILE:min2048_core>"
                    "-instr-profile=${PROFDATA_FILE}"
                COMMAND "${LLVM_COV_EXECUTABLE}" show
                    "$<TARGET_FILE:Min2048_cli>"
                    "-object=$<TARGET_FILE:min2048_core>"
                    "-instr-profile=${PROFDATA_FILE}"
                    -format=html
                    "-output-dir=${COV_HTML_DIR}"
                DEPENDS Min2048_cli min2048_core
                WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
                COMMENT "Merging LLVM coverage profiles and generating report"
                VERBATIM
            )
        else()
            message(WARNING "ENABLE_COVERAGE is ON, but llvm-profdata or llvm-cov was not found in PATH")
        endif()
    else()
        message(FATAL_ERROR "ENABLE_COVERAGE requires Clang (use the 'coverage' preset)")
    endif()
endif()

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
