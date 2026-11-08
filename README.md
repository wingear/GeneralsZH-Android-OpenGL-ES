# Command & Conquer: Generals Zero Hour — Android (OpenGL ES backend)

<img src="assets/photo-main-menu.jpg" alt="Generals Zero Hour main menu running on a phone" width="100%">

<table>
<tr>
<td width="50%"><img src="assets/photo-skirmish.jpg" alt="Skirmish: base under construction, full UI and command bar" width="100%"></td>
<td width="50%"><img src="assets/photo-general-select.jpg" alt="General selection screen: USA Air Force General" width="100%"></td>
</tr>
</table>

*Running on a CMF Phone 2 Pro (Dimensity 7300 Pro, Mali-G615 MC2) — a device
DXVK cannot even create a Vulkan device on.*

**A fork of [tarek369/GeneralsZH-Android](https://github.com/tarek369/GeneralsZH-Android)
that replaces DXVK→Vulkan with a hand-written D3D8→OpenGL ES 3.0 backend**, so the
port runs on mid-range phones whose Vulkan drivers DXVK rejects.

The upstream port is excellent — but it only starts on flagship GPUs. DXVK 2.6
requires a set of desktop-class Vulkan features (`VK_EXT_robustness2`,
`graphicsPipelineLibrary`, `transformFeedback`, …). On a Dimensity 7200 (Mali-G615)
device creation fails outright:

```
info: Required Vulkan extension VK_EXT_robustness2 not supported
err:  DxvkAdapter: Failed to create device
```

This fork adds **`libd3d8_gles.so`** — a drop-in reimplementation of the D3D8
subset the engine actually uses, on top of GLES 3.0. The engine is unchanged in
its rendering logic: it still speaks DirectX 8, we just answer in GLES.

> ⚠️ **You must own a legal copy of the game.** No game assets are included in
> this repository or in any release built from it.

---

## Status

| Feature | Status |
|---------|--------|
| D3D8 → GLES 3.0 rendering (`libd3d8_gles.so`) | ✅ |
| Main menu, text, shell map | ✅ |
| Skirmish gameplay | ✅ |
| Shadows — volumes, projected, decals | ✅ |
| Water, particles, heat-haze (smudge) | ✅ |
| Audio (OpenAL Soft / OpenSL) | ✅ (occasional clicks under thermal throttling) |
| Touch controls (RTS gesture set) | ✅ |
| Video cutscenes (FFmpeg) | ✅ |
| Multiplayer | ❌ untested |

Frame pacing is capped by the engine's fixed 30 Hz logic tick, so **30 fps is the
ceiling by design** (`BaseFps=30`, deliberately never changed — it is what keeps
replays and multiplayer deterministic).

### Tested devices

| Device | SoC / GPU | Result |
|--------|-----------|--------|
| CMF Phone 2 Pro | Dimensity 7300 Pro, Mali-G615 MC2 | Full 30 fps in menu and skirmish |
| Redmi Note 11S | Helio G96, Mali-G57 MC2 | Playable; needs Medium LOD + render scale (see below) |

DXVK is still available on the same build — drop a file called `renderer.txt`
containing `dxvk` into the app's internal storage to switch back. GLES is the
default.

---

## How to play

1. Grab the APK from the [Releases page](../../releases) and install it.
2. Copy your own game data to
   `Android/data/me.generalsx.zh/files/GameData/` — all `.big` files from your
   Generals + Zero Hour install, flat in that folder, plus the Zero Hour
   `Data/Scripts/` folder (see below).
3. Launch **Generals ZH**.

### Where to get the game data

Any legitimate copy works — the port needs the `.big` archives and the Zero Hour
skirmish AI scripts:

- **[Steam](https://store.steampowered.com/app/2732960/)** — cheapest and
  easiest, includes the base game and Zero Hour. Files land in
  `…\steamapps\common\Command and Conquer Generals Zero Hour\`
- EA App / Origin, or any retail install

Copy every `.big` file from that folder, and its `Data\Scripts\` folder
(`SkirmishScripts.scb`, `MultiplayerScripts.scb`, `Scripts.ini`) to
`GameData/Data/Scripts/`. The scripts are loose files, not inside any `.big`:
without them the skirmish AI never builds anything and shows as *defeated* in
the communicator. Take them from the Zero Hour folder, not the base Generals one.
You need roughly **2 GB free** on the phone.

Fonts are bundled and extracted on first launch. If your copy lacks
`Art/Textures/shadow.tga` and `shadowi.tga` (some repacks drop the base
`Textures.big`), place them in `GameData/Art/Textures/` — otherwise unit shadow
blobs render as grey squares.

## Touch controls

The 2003 engine expects a mouse with two buttons, a scroll wheel and a cursor
that exists even when nothing is pressed. Mapping that onto a touchscreen
naively (tap = left click, long press = right click) makes an RTS miserable, so
this fork ships a gesture scheme built around *"the map lives under your
finger"*:

| Gesture | Action |
|---------|--------|
| Tap on the world | Left click — order, rally point, button |
| Drag one finger | Pan the camera; the map tracks your finger 1:1 |
| Double tap on a unit | Select every unit of that type on screen |
| Double tap on the ground | Deselect (right click) |
| Double tap, then hold and drag | Selection box — the first click is swallowed, so you never issue a stray order |
| Long press, finger still | Right click |
| Two-finger drag | Pan; **pinch** zooms 1:1 through the actual camera height, so the ground stays glued to your fingers |
| Drag over the UI | Ordinary left-drag, for scrollbars and lists |
| While placing a building | One finger positions it, a second finger rotates it toward that point; lift both to place |

Everything is one state machine over SDL finger events, so the same code path
serves Android and iOS. The details that make it feel right are small: taps fire
immediately rather than waiting out the double-tap window (no perceptible input
lag), a dead zone keeps a slightly smudged tap a tap, and after you lift the
rotation finger the building goes back to following the first one.

## Changes in v1.1

See the [full v1.1 release notes](docs/RELEASES/v1.1.md) for the touch HUD redesign,
rounded-corner/cutout handling, tabbed settings, MSAA/FXAA, achievements window,
menu rendering changes and fixes since v1.0. The new menu resources are included
in the APK; your own retail game data is still required.

## Tuning for weak GPUs

Two knobs, both read from the app's internal storage on startup:

| File | Content | Effect |
|------|---------|--------|
| `resscale.txt` | `0.5` … `1.0` | Internal render resolution scale; the frame is upscaled to the window and taps are remapped. `0.8` is a good default on Mali-G57 |
| `Options.ini` (in `GameData/`) | `StaticGameLOD = Medium` | Engine LOD: shadow volumes become decals, fewer particles — roughly halves draw calls |

Measured on Redmi Note 11S over the deterministic shell-map cycle: heavy scenes
went from 66–82 ms/frame to 42–46 ms with both knobs applied.

---

## Troubleshooting

### "There was a problem parsing the package"

Reported on Samsung / Android 14 — and it was **free space**, not a corrupt
download. Android needs room for its own copy of the package while installing,
and the game needs room for the data afterwards; when storage runs short the
installer reports this same unhelpful message. After freeing space the very same
APK installed and the game ran normally.

| What | Space |
|------|-------|
| The APK | ~130 MB |
| Installation overhead (system's own copy) | a few hundred MB |
| Game data (`.big` files) | ~2 GB |
| A build with the data bundled inside | that size again while it extracts |

Keep ~3 GB free for the plain APK, ~6 GB if you use a data-bundled build. Also
check that the file transferred completely — a truncated copy produces the same
error.

### Installation fails over an existing copy

Uninstall the old build first. Releases are signed with the standard Android
debug key, and Android refuses to replace a package that was signed with a
different key.

### Grey squares under units instead of shadows

Your copy is missing `shadow.tga` / `shadowi.tga` — see
[Where to get the game data](#where-to-get-the-game-data).

---

## Build from source

See [`docs/ANDROID-GLES-BUILD.md`](docs/ANDROID-GLES-BUILD.md) for the full
toolchain setup and the scripts in
[`scripts/build/android/gles/`](scripts/build/android/gles/).

Short version:

```bash
git submodule update --init references/fbraz3-dxvk   # D3D8 headers (ABI source of truth)
export ANDROID_NDK_HOME=/path/to/android-ndk-r27b
export GENERALS_SRC=$PWD

scripts/build/android/gles/build-engine.sh    # configure + build libmain.so + libd3d8_gles.so
scripts/build/android/gles/package-apk.sh     # repackage a signed, debuggable APK
```

---

## How the GLES backend works

```
┌───────────────────────────────────────────────┐
│            Game engine (unchanged)             │
│     DirectX 8 calls — fixed-function only      │
├───────────────────────────────────────────────┤
│  libd3d8_gles.so                               │
│    • same d3d8.h ABI, Direct3DCreate8 export   │
│    • FVF parser → vertex attribute layout      │
│    • one uber-shader emulating the fixed       │
│      function pipeline: 2 texture stages,      │
│      combiner ops, alpha test, vertex lighting │
│    • render-to-texture, stencil shadow volumes │
│    • per-draw GL state caching                 │
├───────────────────────────────────────────────┤
│  OpenGL ES 3.0 driver (Mali / Adreno)          │
└───────────────────────────────────────────────┘
```

The engine reports pixel/vertex shader caps as 0, so it selects its own
fixed-function paths — which is exactly the subset that maps cleanly onto GLES.

The interesting parts (and the bugs that took the longest to find) are written up
in [`docs/GLES-BACKEND.md`](docs/GLES-BACKEND.md): why EGL depth/stencil does not
survive mid-frame FBO switches on a tiler, how a `0x80808080` stencil reference
value silently becomes `0` in GL, and why `glMapBufferRange` is unusable on this
Mali driver.

---

## Lineage & credits

This fork stands on a chain of community work:

- **Westwood / EA Pacific** — the original game
- **EA** — the GPL v3 source release
- **[TheSuperHackers](https://github.com/TheSuperHackers/GeneralsGameCode)** — community mainline, build modernization
- **[Fighter19](https://github.com/Fighter19/CnC_Generals_Zero_Hour)** — Unix/64-bit port: SDL3, DXVK approach, FreeType text
- **[fbraz3/GeneralsX](https://github.com/fbraz3/GeneralsX)** — macOS/Linux port, D3D8 headers used here
- **[ammaarreshi/Generals-Mac-iOS-iPad](https://github.com/ammaarreshi/Generals-Mac-iOS-iPad)** — iOS/iPadOS port, touch controls
- **[tarek369/GeneralsZH-Android](https://github.com/tarek369/GeneralsZH-Android)** — **the direct upstream of this fork**: the Android arm64 port, NDK build, APK packaging, first-ever DXVK-for-Android build
- **This fork** — the D3D8→GLES 3.0 backend, mid-range GPU support, shadow/water/particle fixes, audio, render scaling

Engine code is **GPL v3** (EA's release → the chain above → this fork).

---

## Legal

This repository contains no game assets, data files, or copyrighted game content.
It is an engine port; you must supply your own legally obtained copy of the game.

The packaging scripts include an option to bundle *your own* game data into a
single APK for convenience on *your own* devices. **An APK built that way contains
EA's copyrighted assets and must not be redistributed.**

Command & Conquer is a trademark of Electronic Arts Inc. This project is not
affiliated with or endorsed by Electronic Arts.
