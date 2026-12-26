#!/usr/bin/env bash
set -euo pipefail

# Cross-compiles a minimal static LGPL ARM64 FFmpeg (libavcodec.a + libavutil.a,
# WMV2 decoder only) for Android arm64-v8a (API 30, Cortex-A77, 16 KB aligned).

FFMPEG_VER="${FFMPEG_VER:-7.1.1}"
OUT_DIR="${1:-/mnt/c/Users/dmill/Documents/AntigravityWorkingDir/projects/timesplitters-collection/build/android-deps/ffmpeg}"
NDK_DIR="${ANDROID_NDK_HOME:-/root/Android/Sdk/ndk/28.2.13676358}"
API="${ANDROID_API:-30}"

TOOLCHAIN="$NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64"
CC="$TOOLCHAIN/bin/aarch64-linux-android${API}-clang"
CXX="$TOOLCHAIN/bin/aarch64-linux-android${API}-clang++"
AR="$TOOLCHAIN/bin/llvm-ar"
NM="$TOOLCHAIN/bin/llvm-nm"
RANLIB="$TOOLCHAIN/bin/llvm-ranlib"
STRIP="$TOOLCHAIN/bin/llvm-strip"
SYSROOT="$TOOLCHAIN/sysroot"

if [ ! -x "$CC" ]; then
    echo "ERROR: Android NDK clang not found at $CC" >&2
    exit 1
fi

WORK="/tmp/ffmpeg_arm64_build"
rm -rf "$WORK"
mkdir -p "$WORK" "$OUT_DIR"
cd "$WORK"

TARBALL="ffmpeg-${FFMPEG_VER}.tar.xz"
URL="https://ffmpeg.org/releases/${TARBALL}"
echo "=== Downloading ${URL} ==="
curl -fL --retry 3 -o "$TARBALL" "$URL"
tar -xf "$TARBALL"
cd "ffmpeg-${FFMPEG_VER}"

echo "=== Configuring minimal LGPL ARM64 FFmpeg (wmv2 decoder only) ==="
./configure \
    --prefix="$OUT_DIR" \
    --target-os=android \
    --arch=aarch64 \
    --cpu=cortex-a77 \
    --enable-cross-compile \
    --cc="$CC" \
    --cxx="$CXX" \
    --as="$CC" \
    --ar="$AR" \
    --nm="$NM" \
    --ranlib="$RANLIB" \
    --strip="$STRIP" \
    --sysroot="$SYSROOT" \
    --extra-cflags="-O2 -fPIC -fno-stack-protector -ffunction-sections -fdata-sections" \
    --extra-ldflags="-Wl,-z,max-page-size=16384" \
    --enable-static \
    --disable-shared \
    --enable-pic \
    --disable-everything \
    --disable-programs \
    --disable-doc \
    --disable-debug \
    --disable-network \
    --disable-avdevice \
    --disable-avformat \
    --disable-swresample \
    --disable-swscale \
    --disable-avfilter \
    --disable-vulkan \
    --disable-iconv \
    --disable-zlib \
    --disable-bzlib \
    --disable-lzma \
    --disable-autodetect \
    --enable-decoder=wmv2

echo "=== Building & Installing ==="
make -j"$(nproc)"
make install

echo "=== Installed ARM64 FFmpeg artifacts ==="
ls -lh "$OUT_DIR/lib/libavcodec.a" "$OUT_DIR/lib/libavutil.a"
rm -rf "$WORK"
echo "[OK] Minimal static ARM64 FFmpeg installed to $OUT_DIR"
