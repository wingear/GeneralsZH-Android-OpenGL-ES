#!/usr/bin/env bash
# Build the minimal static FFmpeg the Android engine links for audio and video:
#   * audio: wav/mp3 demuxers, PCM / IMA+MS ADPCM / MP3 decoders
#   * video: bink demuxer, binkvideo/binkaudio decoders + swscale (.bik cutscenes)
# Output: $FFMPEG_PREFIX/{include,lib/libav*.a,lib/libswscale.a}, picked up by
# build-engine.sh through -DSAGE_ANDROID_FFMPEG_PREFIX. Without it the engine
# falls back to a decoder stub and every sound is silent.
#
# --enable-pic --disable-asm: the .a files end up inside libmain.so, and the
# aarch64 asm paths emit text relocations a shared object cannot carry.
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
require_ndk
need curl
need make

FFMPEG_VER="${FFMPEG_VER:-7.1}"
FFMPEG_SRC="${FFMPEG_SRC:-$GENERALS_SRC/build/ffmpeg-$FFMPEG_VER}"
API=24
TC="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64"

if [ ! -f "$FFMPEG_SRC/configure" ]; then
	echo "=== fetching ffmpeg $FFMPEG_VER ==="
	mkdir -p "$FFMPEG_SRC"
	curl -fsSL "https://ffmpeg.org/releases/ffmpeg-$FFMPEG_VER.tar.xz" \
		| tar -xJ -C "$FFMPEG_SRC" --strip-components=1 || exit 1
fi

echo "=== configure ffmpeg -> $FFMPEG_PREFIX ==="
cd "$FFMPEG_SRC" || exit 1
./configure \
	--prefix="$FFMPEG_PREFIX" \
	--target-os=android --arch=aarch64 --cpu=armv8-a --enable-cross-compile \
	--sysroot="$TC/sysroot" \
	--cc="$TC/bin/aarch64-linux-android$API-clang" \
	--cxx="$TC/bin/aarch64-linux-android$API-clang++" \
	--ar="$TC/bin/llvm-ar" --nm="$TC/bin/llvm-nm" \
	--ranlib="$TC/bin/llvm-ranlib" --strip="$TC/bin/llvm-strip" \
	--enable-static --disable-shared --enable-pic --disable-asm \
	--disable-everything --disable-autodetect --disable-programs --disable-doc \
	--disable-avdevice --disable-avfilter --disable-swresample --disable-postproc \
	--disable-network \
	--enable-avformat --enable-avcodec --enable-swscale \
	--enable-demuxer=wav,mp3,bink \
	--enable-parser=mpegaudio \
	--enable-decoder=pcm_s16le,pcm_u8,pcm_s24le,adpcm_ima_wav,adpcm_ms,mp3,mp3float \
	--enable-decoder=binkvideo,binkaudio_rdft,binkaudio_dct \
	> "$FFMPEG_SRC/configure.log" 2>&1 \
	|| { tail -20 "$FFMPEG_SRC/configure.log"; echo "FFMPEG CONFIGURE FAILED"; exit 1; }

echo "=== build ffmpeg ($JOBS jobs) ==="
make -j "$JOBS" >/dev/null && make install >/dev/null || { echo "FFMPEG BUILD FAILED"; exit 1; }
ls -la "$FFMPEG_PREFIX"/lib/*.a
echo "FFMPEG OK"
