#!/usr/bin/env bash
# Configure + build the engine (libmain.so) and the GLES backend
# (libd3d8_gles.so) for Android arm64.
#
# DXVK is NOT built here: it is dlopen'd at runtime and its prebuilt .so ships in
# the upstream APK. Only its headers are needed, and those come from the
# references/fbraz3-dxvk submodule.
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
require_ndk
need cmake
need ninja

DEPS_ARGS=()
if [ -n "$GENERALS_DEPS" ]; then
	DEPS_ARGS=(
		-DFETCHCONTENT_SOURCE_DIR_GLM="$GENERALS_DEPS/glm"
		-DFETCHCONTENT_SOURCE_DIR_FREETYPE="$GENERALS_DEPS/freetype"
		-DFETCHCONTENT_SOURCE_DIR_OPENAL_SOFT="$GENERALS_DEPS/openal"
		-DFETCHCONTENT_SOURCE_DIR_SDL3="$GENERALS_DEPS/sdl3"
		-DFETCHCONTENT_SOURCE_DIR_SDL3_IMAGE="$GENERALS_DEPS/sdl3_image"
		-DFETCHCONTENT_SOURCE_DIR_GAMESPY="$GENERALS_DEPS/gamespy"
		-DFETCHCONTENT_SOURCE_DIR_LZHL="$GENERALS_DEPS/lzhl/CompLibHeader"
	)
fi

# Without FFmpeg the engine links a decoder stub: OpenAL runs but plays silence.
if [ ! -f "$FFMPEG_PREFIX/lib/libavformat.a" ]; then
	echo "FFmpeg not found in $FFMPEG_PREFIX — run build-ffmpeg.sh first (or set FFMPEG_PREFIX)"
	exit 1
fi

echo "=== configure ==="
echo "  src:    $GENERALS_SRC"
echo "  build:  $GENERALS_BUILD"
echo "  ndk:    $ANDROID_NDK_HOME"
echo "  ffmpeg: $FFMPEG_PREFIX"

cmake -S "$GENERALS_SRC" -B "$GENERALS_BUILD" -G Ninja \
	-DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
	-DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 -DANDROID_STL=c++_static \
	-DSAGE_USE_DX8=OFF -DSAGE_USE_SDL3=ON -DSAGE_USE_OPENAL=ON -DSAGE_USE_GLM=ON \
	-DSAGE_DXVK_PREBUILT=ON \
	-DSAGE_ANDROID_FFMPEG_PREFIX="$FFMPEG_PREFIX" \
	"${DEPS_ARGS[@]}" \
	-DSAGE_USE_DETERMINISTIC_MATH=OFF \
	-DRTS_BUILD_GENERALS=OFF -DRTS_BUILD_CORE_TOOLS=OFF \
	-DRTS_BUILD_ZEROHOUR_TOOLS=OFF -DRTS_BUILD_ZEROHOUR_EXTRAS=OFF \
	-DRTS_BUILD_OPTION_FFMPEG=OFF -DSAGE_UPDATE_CHECK=OFF -DRTS_CRASHDUMP_ENABLE=OFF \
	-DRTS_BUILD_OPTION_SAGE_PATCH=OFF \
	-DCMAKE_C_FLAGS="-DANDROID" -DCMAKE_CXX_FLAGS="-DANDROID -std=c++20" || exit 1

exec "$(dirname "${BASH_SOURCE[0]}")/rebuild.sh"
