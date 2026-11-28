#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="${BUILD_DIR:-build-linux}"
CONFIG="${1:-Release}"
DIST_DIR="${DIST_DIR:-dist}"
EXECUTABLE_NAME="retris"

echo "========================================"
echo " Retris - Linux Build Script"
echo "========================================"
echo "Configuration: ${CONFIG}"
echo

echo "[1/3] Configuring CMake..."
cmake -B "${BUILD_DIR}" -S . -DCMAKE_BUILD_TYPE="${CONFIG}"
echo

echo "[2/3] Building Retris (${CONFIG})..."
cmake --build "${BUILD_DIR}" --config "${CONFIG}" --parallel
echo

echo "[3/3] Copying to dist folder..."
mkdir -p "${DIST_DIR}"

SOURCE_EXE="${BUILD_DIR}/${EXECUTABLE_NAME}"
if [[ ! -f "${SOURCE_EXE}" ]]; then
    SOURCE_EXE="${BUILD_DIR}/${CONFIG}/${EXECUTABLE_NAME}"
fi

if [[ ! -f "${SOURCE_EXE}" ]]; then
    echo "ERROR: Failed to find built executable: ${EXECUTABLE_NAME}" >&2
    exit 1
fi

cp -f "${SOURCE_EXE}" "${DIST_DIR}/${EXECUTABLE_NAME}"
cp -f "src/retris.glsl" "${DIST_DIR}/retris.glsl"
cp -f "src/retris.ttf" "${DIST_DIR}/retris.ttf"
chmod +x "${DIST_DIR}/${EXECUTABLE_NAME}"

echo
echo "========================================"
echo " Build succeeded!"
echo " Output: ${DIST_DIR}/${EXECUTABLE_NAME}"
echo "========================================"

bash tools/package.sh "${DIST_DIR}" linux-x64 retris retris.ttf retris.glsl
