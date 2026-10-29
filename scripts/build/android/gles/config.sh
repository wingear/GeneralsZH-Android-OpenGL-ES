#!/usr/bin/env bash
# Shared configuration for the GLES-backend Android build scripts.
# Override any of these in the environment; nothing here is machine-specific.
#
#   ANDROID_NDK_HOME  path to NDK r27b            (required)
#   GENERALS_SRC      repository root             (default: two dirs up from this file)
#   GENERALS_BUILD    CMake build tree            (default: $GENERALS_SRC/build/android-gles)
#   GENERALS_OUT      staging dir for artifacts   (default: $GENERALS_SRC/build/android-out)
#   GENERALS_DEPS     pre-fetched dependencies    (optional, see below)
#   KEYSTORE          signing keystore            (default: ~/.android/debug.keystore)
#   KEYSTORE_PASS / KEY_ALIAS / KEY_PASS          (default: android / androiddebugkey / android)
#   BASE_APK          upstream APK to repackage   (default: $GENERALS_OUT/GeneralsZH-base.apk)
#   PKG               application id              (default: me.generalsx.zh)
#   FFMPEG_PREFIX     minimal Android FFmpeg      (default: $GENERALS_SRC/build/ffmpeg-android,
#                                                  produced by build-ffmpeg.sh; without it audio is silent)
#
# GENERALS_DEPS: the CMake project fetches SDL3, OpenAL, FreeType, GLM, GameSpy
# and LZHL with FetchContent. Point GENERALS_DEPS at a directory holding
# pre-cloned copies (glm/ freetype/ openal/ sdl3/ sdl3_image/ gamespy/ lzhl/) to
# build offline; leave it unset to let CMake download them.

set -uo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
: "${GENERALS_SRC:=$(cd "$SCRIPT_DIR/../../../.." && pwd)}"
: "${GENERALS_BUILD:=$GENERALS_SRC/build/android-gles}"
: "${GENERALS_OUT:=$GENERALS_SRC/build/android-out}"
: "${GENERALS_DEPS:=}"
: "${KEYSTORE:=$HOME/.android/debug.keystore}"
: "${KEYSTORE_PASS:=android}"
: "${KEY_ALIAS:=androiddebugkey}"
: "${KEY_PASS:=android}"
: "${BASE_APK:=$GENERALS_OUT/GeneralsZH-base.apk}"
: "${PKG:=me.generalsx.zh}"
: "${FFMPEG_PREFIX:=$GENERALS_SRC/build/ffmpeg-android}"
: "${JOBS:=$(nproc 2>/dev/null || echo 4)}"

mkdir -p "$GENERALS_OUT"

need() {
	command -v "$1" >/dev/null 2>&1 || { echo "missing tool: $1${2:+ ($2)}"; exit 1; }
}

require_ndk() {
	if [ -z "${ANDROID_NDK_HOME:-}" ] || [ ! -d "$ANDROID_NDK_HOME" ]; then
		echo "ANDROID_NDK_HOME is not set or does not exist"
		echo "  get NDK r27b: https://dl.google.com/android/repository/android-ndk-r27b-linux.zip"
		exit 1
	fi
	export ANDROID_NDK="$ANDROID_NDK_HOME"
}
