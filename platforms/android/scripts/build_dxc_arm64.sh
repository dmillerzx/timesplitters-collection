#!/usr/bin/env bash
set -euo pipefail

# Cross-compiles Android ARM64 (arm64-v8a, API 30, 16 KB ELF page-aligned)
# DirectXShaderCompiler (libdxcompiler.so) via Android NDK + Ninja.
#
# Output layout matches build_apk.ps1 / build_android_libs.ps1:
#   <OUT_DIR>/lib/libdxcompiler.so
#   <OUT_DIR>/include/dxc/{dxcapi.h,WinAdapter.h}

DXC_TAG="${DXC_TAG:-v1.9.2609}"
OUT_DIR="${1:-/mnt/c/Users/dmill/Documents/AntigravityWorkingDir/projects/timesplitters-collection/build/android-deps/dxc}"
NDK_DIR="${ANDROID_NDK_HOME:-/root/Android/Sdk/ndk/28.2.13676358}"
API="${ANDROID_API:-30}"
JOBS="${DXC_JOBS:-4}"

TOOLCHAIN_CMAKE="$NDK_DIR/build/cmake/android.toolchain.cmake"
TOOLCHAIN_BIN="$NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64/bin"
STRIP="$TOOLCHAIN_BIN/llvm-strip"
READELF="$TOOLCHAIN_BIN/llvm-readelf"

if [ ! -f "$TOOLCHAIN_CMAKE" ]; then
    echo "ERROR: Android NDK toolchain not found at $TOOLCHAIN_CMAKE" >&2
    exit 1
fi

WORK="/tmp/dxc_arm64_16k_build"
SRC="$WORK/src"
mkdir -p "$WORK" "$OUT_DIR/lib" "$OUT_DIR/include/dxc"

if [ ! -d "$SRC/.git" ]; then
    echo "=== Cloning DirectXShaderCompiler (${DXC_TAG}) ==="
    rm -rf "$SRC"
    git clone --depth 1 --branch "$DXC_TAG" --recurse-submodules --shallow-submodules \
        https://github.com/microsoft/DirectXShaderCompiler.git "$SRC"
fi

COMMON_ARGS=(
    -G Ninja
    -C "$SRC/cmake/caches/PredefinedParams.cmake"
    -DCMAKE_BUILD_TYPE=Release
    -DHLSL_DISABLE_SOURCE_GENERATION=ON
    -DHLSL_INCLUDE_TESTS=OFF
    -DSPIRV_BUILD_TESTS=OFF
    -DLLVM_INCLUDE_TESTS=OFF
    -DCLANG_INCLUDE_TESTS=OFF
    -DLLVM_APPEND_VC_REV=OFF
)

echo "=== Step 1: Building host llvm-tblgen & clang-tblgen (-j${JOBS}) ==="
if [ ! -x "$WORK/host/bin/clang-tblgen" ] || [ ! -x "$WORK/host/bin/llvm-tblgen" ]; then
    cmake -S "$SRC" -B "$WORK/host" "${COMMON_ARGS[@]}"
    ninja -j"$JOBS" -C "$WORK/host" llvm-tblgen clang-tblgen
fi

echo "=== Step 2: Cross-compiling Android arm64-v8a libdxcompiler.so (16 KB aligned, -j${JOBS}) ==="
cmake -S "$SRC" -B "$WORK/android" "${COMMON_ARGS[@]}" \
    -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN_CMAKE" \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM="android-${API}" \
    -DANDROID_STL=c++_static \
    -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384" \
    -DLLVM_TABLEGEN="$WORK/host/bin/llvm-tblgen" \
    -DCLANG_TABLEGEN="$WORK/host/bin/clang-tblgen" \
    -DLLVM_HOST_TRIPLE=aarch64-linux-android

ninja -j"$JOBS" -C "$WORK/android" dxcompiler

echo "=== Step 3: Stripping & Verifying 16 KB ELF Alignment ==="
TMP_OUT="$WORK/libdxcompiler.so"
"$STRIP" --strip-unneeded -o "$TMP_OUT" "$WORK/android/lib/libdxcompiler.so"

"$READELF" -d "$TMP_OUT" | grep -E "NEEDED|SONAME"
if "$READELF" -d "$TMP_OUT" | grep -q "libc\.so\.6"; then
    echo "ERROR: libdxcompiler.so links glibc (libc.so.6) instead of Bionic!" >&2
    exit 1
fi

"$READELF" -l "$TMP_OUT" | grep "LOAD"
BAD_ALIGN=$("$READELF" -l "$TMP_OUT" | awk '/^  LOAD/{print $NF}' | awk '{v=strtonum($1); if (v < 16384 || (v % 16384) != 0) print $1}')
if [ -n "$BAD_ALIGN" ]; then
    echo "ERROR: libdxcompiler.so has non-16KB PT_LOAD alignment: $BAD_ALIGN" >&2
    exit 1
fi

cp -f "$TMP_OUT" "$OUT_DIR/lib/libdxcompiler.so"
cp -f "$SRC/include/dxc/dxcapi.h" "$SRC/include/dxc/WinAdapter.h" "$OUT_DIR/include/dxc/"
ls -lh "$OUT_DIR/lib/libdxcompiler.so"
if [ "${KEEP_WORK:-0}" != "1" ]; then
    rm -rf "$WORK"
fi
echo "[OK] 16 KB-aligned Android arm64 libdxcompiler.so installed to $OUT_DIR/lib/libdxcompiler.so"
