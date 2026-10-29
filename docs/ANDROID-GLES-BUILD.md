# Building the Android GLES port

The build produces two native libraries and repackages them into an APK:

| Artifact | What it is |
|----------|-----------|
| `libmain.so` | the engine itself (`z_generals` target) |
| `libd3d8_gles.so` | the D3D8→GLES 3.0 backend (`d3d8_gles` target) |

Everything else in the APK — the SDL activity, SDL3, OpenAL, FreeType, DXVK —
comes from an upstream APK that we repackage, so there is no Gradle/Java
toolchain requirement here.

## Prerequisites

- **Android NDK r27b** — [direct download](https://dl.google.com/android/repository/android-ndk-r27b-linux.zip)
- **CMake 3.25+**, **Ninja**
- **JDK** (for apktool), **zip**, **zipalign**, **apksigner** (Android build-tools)
- A base APK from [upstream releases](https://github.com/tarek369/GeneralsZH-Android/releases)
- The D3D8 headers submodule:

```bash
git submodule update --init references/fbraz3-dxvk
```

Windows users: build inside WSL. Keep the CMake build tree on the Linux
filesystem (not `/mnt/...`) — the 9p filesystem makes builds several times
slower.

## Build

```bash
export ANDROID_NDK_HOME=/opt/android-ndk-r27b
export BASE_APK=/path/to/GeneralsZH-upstream.apk

scripts/build/android/gles/build-ffmpeg.sh   # minimal static FFmpeg (once; without it audio is silent)
scripts/build/android/gles/build-engine.sh   # configure + build (first time)
scripts/build/android/gles/rebuild.sh        # incremental afterwards (~15 s)
scripts/build/android/gles/package-apk.sh    # signed, debuggable APK
```

Artifacts land in `build/android-out/`. Every path is configurable — see
[`scripts/build/android/gles/config.sh`](../scripts/build/android/gles/config.sh).

Signing uses the standard Android debug keystore by default; set `KEYSTORE`,
`KEYSTORE_PASS`, `KEY_ALIAS`, `KEY_PASS` to use your own.

## Getting game data onto the device

```bash
scripts/build/android/gles/push-gamedata.sh /path/to/GameData            # external storage
scripts/build/android/gles/push-gamedata.sh /path/to/GameData internal   # app-internal (run-as)
```

`GameData/` is a flat directory of the `.big` files from your Generals + Zero
Hour install, plus the Zero Hour `Data/Scripts/` folder (loose `.scb` files the
skirmish AI runs on — not inside any `.big`), optionally plus
`Art/Textures/shadow.tga` and `shadowi.tga`.

Alternatively, bundle the data into the APK itself so there is nothing to copy:

```bash
scripts/build/android/gles/package-full-apk.sh /path/to/GameData
```

The app extracts the data on first launch (progress is logged under the
`GeneralsX` tag). **That APK contains copyrighted game data — keep it to your own
devices.**

## Runtime switches

All read from the app's internal storage (`files/`), pushable with
`adb shell run-as me.generalsx.zh sh -c 'echo ... > files/<name>'` on a
debuggable build:

| File | Values | Meaning |
|------|--------|---------|
| `renderer.txt` | `gles` (default) / `dxvk` | rendering backend |
| `resscale.txt` | `0.5` … `1.0` | internal render resolution scale |
| `audio.txt` | `off` | disable audio |

## Debugging

- Engine and backend logs: `adb logcat -s GeneralsX GX-GLES`
- A full stderr log is mirrored to `files/generals-stderr.log`
  (previous run: `generals-stderr-prev.log`)
- Per-draw GL state dumps: write a frame count into `files/gx_diag.txt`; the dump
  appears at `files/gx_drawdump.txt`
- Frame telemetry is printed by `Present` every 300 frames: frame-time p50/p95,
  swap wait, upload bytes, triangle count

After `adb install`, confirm the package actually updated
(`adb shell dumpsys package me.generalsx.zh | grep lastUpdateTime`) — it
occasionally reports success while keeping the old build.
