#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="${BUILD_DIR:-build-miyoo-allium}"
CONFIG="${1:-Release}"
DIST_DIR="${DIST_DIR:-dist}"
PACKAGE_NAME="Retris.pak"

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOOLCHAIN_DIR="$(cd "${ROOT_DIR}/../toolchain" && pwd)"
TOOLCHAIN_ROOT="${TOOLCHAIN_DIR}/sdk/miyoomini-toolchain"
SDK_ARCHIVE="${TOOLCHAIN_DIR}/sdk/miyoomini-toolchain.tar.xz"
SDK_TARGET_ROOT="${TOOLCHAIN_ROOT}/arm-linux-gnueabihf"
SDK_SYSROOT="${TOOLCHAIN_ROOT}/arm-linux-gnueabihf/libc"
COMPAT_ROOT="${TOOLCHAIN_DIR}/sdk/compat"
HOST_BINUTILS_LIB="${COMPAT_ROOT}/usr/lib/x86_64-linux-gnu"

ensure_toolchain() {
    if [[ ! -x "${TOOLCHAIN_DIR}/bin/arm-linux-gnueabihf-gcc" ]]; then
        echo "ERROR: Miyoo toolchain is not installed. Run ${TOOLCHAIN_DIR}/install-local.sh first." >&2
        exit 1
    fi

    if [[ ! -x "${TOOLCHAIN_ROOT}/bin/arm-linux-gnueabihf-c++" ]]; then
        echo "ERROR: Missing SDK C++ compiler: ${TOOLCHAIN_ROOT}/bin/arm-linux-gnueabihf-c++" >&2
        exit 1
    fi
}

ensure_cpp_runtime() {
    local cxx_include_root="${SDK_TARGET_ROOT}/include/c++/8.3.0"
    local libstdcxx_root="${SDK_TARGET_ROOT}/lib"

    if [[ -d "${cxx_include_root}" && -f "${libstdcxx_root}/libstdc++.so" ]]; then
        return
    fi

    if [[ ! -f "${SDK_ARCHIVE}" ]]; then
        echo "ERROR: Missing Miyoo SDK archive: ${SDK_ARCHIVE}" >&2
        exit 1
    fi

    echo "Restoring GCC 8 C++ runtime from the Miyoo SDK archive..."
    tar -xf "${SDK_ARCHIVE}" -C "${TOOLCHAIN_DIR}/sdk" \
        miyoomini-toolchain/arm-linux-gnueabihf/include/c++ \
        miyoomini-toolchain/arm-linux-gnueabihf/lib \
        miyoomini-toolchain/arm-linux-gnueabihf/libc/lib \
        miyoomini-toolchain/arm-linux-gnueabihf/libc/usr/lib
}

reset_incompatible_build_dir() {
    local cache_path="${ROOT_DIR}/${BUILD_DIR}/CMakeCache.txt"

    if [[ ! -f "${cache_path}" ]]; then
        return
    fi

    if ! grep -Fq "RETRIS_MIYOO_ALLIUM:BOOL=ON" "${cache_path}" || \
       ! grep -Fq "CMAKE_TOOLCHAIN_FILE" "${cache_path}"; then
        echo "Removing incompatible CMake cache at ${ROOT_DIR}/${BUILD_DIR}"
        rm -rf "${ROOT_DIR:?}/${BUILD_DIR}"
    fi
}

echo "========================================"
echo " Retris - Miyoo Allium Build Script"
echo "========================================"
echo "Configuration: ${CONFIG}"
echo "Toolchain: ${TOOLCHAIN_DIR}"
echo

ensure_toolchain
ensure_cpp_runtime
reset_incompatible_build_dir

export LD_LIBRARY_PATH="${HOST_BINUTILS_LIB}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
export PKG_CONFIG_SYSROOT_DIR="${SDK_SYSROOT}"
export PKG_CONFIG_LIBDIR="${SDK_SYSROOT}/usr/lib/pkgconfig:${SDK_SYSROOT}/usr/share/pkgconfig"

echo "[1/3] Configuring CMake..."
cmake -B "${BUILD_DIR}" -S . \
    -DCMAKE_BUILD_TYPE="${CONFIG}" \
    -DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN_DIR}/cmake/miyoomini-toolchain.cmake" \
    -DRETRIS_MIYOO_ALLIUM=ON
echo

echo "[2/3] Building Retris for Miyoo Allium..."
cmake --build "${BUILD_DIR}" --config "${CONFIG}" --target miyoo-allium --parallel
echo

echo "[3/3] Copying Allium package to dist folder..."
PACKAGE_SOURCE="${BUILD_DIR}/miyoo-allium/${PACKAGE_NAME}"
PACKAGE_DEST_ROOT="${DIST_DIR}/miyoo-allium"
PACKAGE_DEST="${PACKAGE_DEST_ROOT}/${PACKAGE_NAME}"

if [[ ! -d "${PACKAGE_SOURCE}" ]]; then
    echo "ERROR: Failed to find generated Allium package: ${PACKAGE_SOURCE}" >&2
    exit 1
fi

mkdir -p "${PACKAGE_DEST_ROOT}"
mkdir -p "${PACKAGE_DEST}"
cp -a "${PACKAGE_SOURCE}/." "${PACKAGE_DEST}/"

echo
echo "========================================"
echo " Build succeeded!"
echo " Output: ${PACKAGE_DEST}"
echo "========================================"

bash tools/package.sh "${DIST_DIR}" linux-armv7 miyoo-allium/Retris.pak/launch.sh miyoo-allium/Retris.pak/retris miyoo-allium/Retris.pak/retris.ttf
