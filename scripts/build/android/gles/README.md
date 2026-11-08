# GLES backend build scripts

Bash scripts for building and packaging the OpenGL ES variant of the Android
port. See [`docs/ANDROID-GLES-BUILD.md`](../../../../docs/ANDROID-GLES-BUILD.md)
for the full walkthrough.

| Script | Purpose |
|--------|---------|
| `config.sh` | shared configuration; every path is an overridable environment variable |
| `build-ffmpeg.sh` | minimal static FFmpeg for audio/video decoding (wav/mp3/bink); run once before `build-engine.sh` |
| `build-engine.sh` | CMake configure + first build |
| `rebuild.sh` | incremental rebuild, stages `libmain.so` / `libd3d8_gles.so` |
| `package-apk.sh` | repackage a base APK with the built libraries, debuggable + fullscreen theme, sign |
| `package-full-apk.sh` | additionally bundle a `GameData/` directory into the APK (self-extracting on first launch) |
| `push-gamedata.sh` | copy `GameData/` to a connected device (external or app-internal storage) |

Nothing here is machine-specific: set `ANDROID_NDK_HOME` and `BASE_APK`, and the
rest defaults to paths inside the repository.

### Versioned releases

Use `RELEASE_VERSION=1.1 RELEASE_VERSION_CODE=11 ./scripts/build/android/gles/package-apk.sh`
after rebuilding. Increase the Android version code for every release. The normal
APK includes the project achievements layout and transition through the existing
startup extraction manifest; it does not include retail game archives.
