#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${ROOT_DIR}/build-cov"
RUN_BINARY=1

for arg in "$@"; do
    case "${arg}" in
        --no-run)
            RUN_BINARY=0
            ;;
        -h|--help)
            echo "Usage: ./build.sh [--no-run]"
            echo "  Clean-configures, builds Min2048_cli + min2048_core with Clang coverage,"
            echo "  runs the binary (unless --no-run is passed), and generates the coverage report."
            exit 0
            ;;
        *)
            echo "Unknown option: ${arg}" >&2
            exit 1
            ;;
    esac
done

echo "==> Cleaning ${BUILD_DIR}"
rm -rf "${BUILD_DIR}"

echo "==> Configuring CMake with Clang and ENABLE_COVERAGE=ON"
cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" \
    -DCMAKE_CXX_COMPILER=clang++ \
    -DENABLE_COVERAGE=ON

echo "==> Building targets"
cmake --build "${BUILD_DIR}" -j"$(nproc)"

if [[ "${RUN_BINARY}" -eq 1 ]]; then
    echo "==> Running instrumented binary to capture .profraw"
    LLVM_PROFILE_FILE="${BUILD_DIR}/min2048-%p.profraw" "${BUILD_DIR}/Min2048_cli"
fi

if compgen -G "${BUILD_DIR}/*.profraw" > /dev/null; then
    echo "==> Generating coverage report"
    cmake --build "${BUILD_DIR}" --target coverage
    echo "==> HTML report ready at: ${BUILD_DIR}/coverage-html/index.html"
else
    echo "==> Skipping coverage target (no .profraw files in ${BUILD_DIR})."
    echo "    Run with LLVM_PROFILE_FILE='${BUILD_DIR}/min2048-%p.profraw' and then:"
    echo "    cmake --build '${BUILD_DIR}' --target coverage"
fi
