# D3D8 → OpenGL ES 3.0 backend (`libd3d8_gles.so`)

Engineering notes from replacing DXVK with a hand-written GLES backend, so the
port runs on mid-range Mali phones. Written for whoever ports this engine next —
most of these bugs cost hours to find and minutes to fix.

---

## 1. Why not DXVK

DXVK 2.6 gates device creation on a set of desktop-class Vulkan features
(`dxvk_adapter.cpp`, `CHECK_FEATURE` chain): `robustness2`, `dynamicRendering`,
`graphicsPipelineLibrary`, `transformFeedback`, `shaderModuleIdentifier`,
`depthClipEnable`, and more. Mali drivers on mid-range SoCs lack several. The
first failing check short-circuits the rest:

```
info: Required Vulkan extension VK_EXT_robustness2 not supported
err:  DxvkAdapter: Failed to create device      →  CreateDevice = 0x8876086A  →  SEGV
```

That is a *class* of problem, not one extension — which is why the fix is a
different backend rather than a patch.

The engine is fixed-function D3D8. It reports shader caps and the engine happily
selects fixed-function paths (`W3DShaderManager` falls back when
`getChipset()` returns unknown). Fixed-function D3D8 maps onto GLES 3.0 almost
1:1, and the whole of `DX8Wrapper` (6.4k lines) only ever touches ~25 device
methods.

## 2. Shape of the backend

`libd3d8_gles.so` exports `Direct3DCreate8` and implements the same COM ABI as
DXVK's d3d8 (headers come from the `references/fbraz3-dxvk` submodule — the ABI
source of truth). `dx8wrapper.cpp` `dlopen`s one or the other based on
`GX_RENDERER` (set from `renderer.txt`, default `gles`).

Core pieces:

- **FVF parser** → `glVertexAttribPointer` layout. The engine uses `XYZ[|NORMAL]
  [|DIFFUSE][|TEX1/TEX2]` plus `XYZRHW` for 2D blits.
- **One uber-shader** emulating the fixed-function pipeline: two texture stages
  with the D3D `COLOROP`/`ALPHAOP` combiner, argument modifiers, alpha test,
  per-vertex directional/point lighting with honest `*MATERIALSOURCE` semantics,
  and texgen (camera-space position / reflection vector / normal).
- **Render-to-texture** for the pillarbox path and for projected-shadow targets.
- **Stencil shadow volumes** (two-pass INCR/DECRSAT + full-screen apply quad).
- **Per-draw state caching** — see §5.

Matrices need no transposition: D3D row-major memory with row vectors is
bit-identical to GL column-major with column vectors.

---

## 3. Rendering bugs worth knowing about

### 3.1 A stencil reference of `0x80808080` silently becomes 0

The engine sets `D3DRS_STENCILREF = 0x80808080`. Passed to `glStencilFunc` as a
`GLint` that is **negative**, and GL clamps the reference to `[0, 2^bits-1]` — so
it became `0`. The `GEQUAL` test then only passed where stencil was already 0:
the INCR pass wrote +1, the DECRSAT pass failed the test everywhere, and shadow
volumes stayed filled — a translucent *cylinder* from each object down to the
ground instead of a shadow blob. From a distance the walls are sub-pixel, so it
looks almost right; zoomed in, it is a tube.

```c
// D3D compares (ref & mask) OP (stencil & mask), truncated to the stencil bit depth
glStencilFunc(func, (GLint)(ref & 0xFFu), mask & 0xFFu);
```

Also: `mask = 0` means "comparison always true" in **both** APIs. Do not
"helpfully" substitute `0xFFFFFFFF`.

### 3.2 EGL depth/stencil does not survive mid-frame FBO switches

On a tile-based GPU, the default framebuffer's depth/stencil is not guaranteed to
be preserved when you bind another FBO mid-frame and come back. The engine does
exactly that (shadow render targets). Symptom: shadow "threads" hanging off every
object edge and translucent slabs, with **tile-shaped stair-stepping** on the
edges — the giveaway that a tiler discarded tiles.

Fix: always render the frame into an offscreen FBO and composite at the end
(the port's pillarbox path, forced on for GLES even when resolutions match).
FBO attachment contents *are* guaranteed.

### 3.3 Viewport Y must not be flipped when rendering into that FBO

Rendering into a texture uses `uFlipY = -1` in the vertex shader so D3D's top row
lands in texture row 0. If you *also* apply the classic D3D→GL viewport
inversion, you flip twice: the battle view slides down, a black band appears at
the top, and taps land in the wrong place.

```c
const GLint glY = m_curFbo ? (GLint)vp->Y : (GLint)(m_rtHeight - vp->Y - vp->Height);
```

### 3.4 `D3DTTFF_PROJECTED` needs a per-pixel divide

Projected shadows set `TEXCOORDINDEX = CAMERASPACEPOSITION` and
`TEXTURETRANSFORMFLAGS = D3DTTFF_PROJECTED | D3DTTFF_COUNT3` (0x103): the texture
matrix emits `(u, v, q)` and the hardware divides per pixel. Take `.xy` without
the divide and the silhouette smears into a vertical column — dramatic for
aircraft (q varies a lot across the decal), nearly invisible for ground units.
Carry `vec3` varyings and divide in the fragment shader.

### 3.5 The shadow-mask lives in the frame's alpha channel

W3D's projected-shadow pass writes an attenuation gradient into the **alpha
channel of the framebuffer** (`COLORWRITEENABLE = ALPHA` only), while the rest of
the scene renders with `COLORWRITEENABLE = RGB` to preserve it; the decal then
lerps with `DESTALPHA`/`INVDESTALPHA`. If your EGL config has no alpha bits,
`dstA` reads as 1 everywhere and the decal replaces the whole receiver patch — a
translucent slab. Request `SDL_GL_ALPHA_SIZE = 8`.

### 3.6 Two-pass shadow volumes and a shared scratch buffer

Dynamic shadow volumes are written into a shared dynamic VB **twice per frame**
(INCR pass, then DECRSAT pass), but the CPU-side silhouette scratch is
overwritten by other shadows in between — so pass 2 drew *different geometry*
than pass 1, and the decrement missed. Fix on the engine side: record the VB/IB
ranges written by pass 1 in the render task and have pass 2 re-draw those ranges
instead of re-emitting geometry (with a generation guard, so a `DISCARD` wrap
invalidates the recorded ranges).

### 3.7 Incomplete mip chains sample black

The engine does not always upload level 0 (texture reduction at lower LODs). An
incomplete mip chain in ES samples as `(0,0,0,1)` — this is what "black dust
blocks" were. Track which levels actually arrived and set
`GL_TEXTURE_BASE_LEVEL` / `GL_TEXTURE_MAX_LEVEL` to the contiguous uploaded
range.

### 3.8 Combiner argument modifiers are not decoration

`D3DTA_ALPHAREPLICATE` (0x20) and `D3DTA_COMPLEMENT` (0x10) ride in the high bits
of stage arguments. Masking them off with `& 0xF` turned scorch marks into solid
black blobs — the falloff was in vertex alpha, selected precisely by
`ALPHAREPLICATE`. Mask with `0x3F` and honour both modifiers.

### 3.9 `CopyRects` from and to the GPU

Two engine paths depend on it beyond plain surface copies:

- **Projected shadows** copy a render target into a texture — there is no CPU
  copy to read, so fall back to `glReadPixels` from the source FBO.
- **Heat haze** (`W3DSmudge`) copies the *back buffer* into a texture every frame
  and distorts it. With a fake back-buffer surface this silently no-ops and the
  effect draws black crosses. Implement it as `glCopyTexSubImage2D` from the
  current FBO.

---

## 4. Mali buffer-upload rules (hard-won, device-specific)

On this driver stack (Mali-G615 / r44p1, Mali-G57), for dynamic vertex/index
buffers:

| Approach | Result |
|----------|--------|
| Full `glBufferData` orphan of the written prefix on every `Unlock` | ✅ the only stable path |
| `glBufferSubData` into a buffer the GPU may still read | ❌ pipeline stall — 141 ms frames |
| `glMapBufferRange` + `UNSYNCHRONIZED`, pointer handed to the engine | ❌ torn geometry (flickering building shadows) |
| `glMapBufferRange` on `Unlock` (engine never sees the pointer), memcpy of the written range | ❌ 15× less upload traffic, no frame-time win, **and audible audio glitches** |
| `GL_MAP_INVALIDATE_RANGE_BIT` | ❌ driver busy-spins forever on the first frame |

The last two are the surprising ones. Mapping cut uploads from ~50 MB/frame to
~3.5 MB/frame with *zero* frame-time change (the freed CPU time simply moved into
swap wait — the phone was GPU-bound), while the map/unmap traffic itself
correlated with audio underruns. Full orphaning of the high-water-mark prefix is
what shipped.

Track a high-water mark per buffer (`DISCARD` resets it, other locks extend it)
and upload only `[0, hwm)` — the engine's dynamic pools are allocated far larger
than they are filled.

---

## 5. Performance work

Baseline was ~30–40 GL calls per draw × ~2000 draws per frame.

- **Per-draw state caching.** Generation counters for world/view/projection,
  texture matrices and the light block; applied-value shadows for every scalar
  uniform, attribute layout, texture-unit binding and element-buffer binding.
  Invalidation points must be exhaustive: the FPS overlay writes raw GL, `Clear`
  touches write masks, a render-target switch re-applies cull winding.
- **`SetRenderState` early-out** on an applied-value table (with the same
  invalidation discipline).
- **No `glGet*` in hot paths.** Save/restore of bindings around uploads was a
  driver sync point; replaced by dirty flags.
- **`glGetError` behind a compile flag** — it is a sync point per call site.
- **Frustum culling the engine does not do.** Units and structures are culled
  properly (`RTS3DScene::Visibility_Check`), but terrain is marked always-visible
  and draws every VB tile of its scroll window (257×257 cells at low camera
  angles) on every shader pass, and water type 0 tessellates and draws *every*
  water polygon on the map each frame. Adding per-tile and per-area frustum tests
  is safe and free.
- **Render scale** (`resscale.txt`) for fill-bound devices: render at 0.8 and let
  the pillarbox composite upscale.

Engine-side knobs that matter on weak GPUs: `StaticGameLOD = Medium` swaps shadow
volumes for decals and cuts the particle cap — roughly halves draw calls.

---

## 6. Diagnostics that paid for themselves

- **Per-draw state dumps** gated by a file flag: dump FVF, stride, blend, depth,
  stencil, cull, combiner ops and bound textures for N frames, then diff a good
  frame against a bad one. This is how the shadow-volume geometry mismatch was
  proven.
- **Measure actual GL state, not intended state.** The `0x80808080` clamp was
  invisible in the engine's values and obvious the moment `glGetIntegerv` was
  called on a live draw. Do this before theorising.
- **Frame telemetry in `Present`**: frame-time p50/p95, time inside
  `SwapWindow` (≈ GPU wait), upload bytes/count, triangles. Low swap time does
  *not* prove you are CPU-bound — the pipeline overlaps, so the bottleneck only
  reveals itself when you relieve the other side.
- **Check thermals before believing a regression.** Hours were lost to "audio
  crackling caused by the last commit" that reproduced on a known-good build:
  `dumpsys thermalservice` showed the SoC at 69 °C with severe throttling after
  long test runs, and `dumpsys media.audio_flinger` showed 8180 underruns. Cool
  the device between A/B runs.
- **Verify installs.** `adb install` occasionally reports success while leaving
  the old package in place; compare `dumpsys package … lastUpdateTime` against
  the APK's build time before concluding a fix "didn't work".

---

## 7. Android integration notes

- APK assets are invisible to `fopen()`. Fonts (and optionally game data) are
  extracted through `AAssetManager` via JNI on first launch, with a size-matched
  skip so re-runs are free and interrupted extractions resume.
- SDL's `SDL_GetAndroidInternalStoragePath()` and friends return **SDL-owned**
  cached pointers. Calling `SDL_free` on them is a double-free — under Scudo
  (Android 13+) it aborts on launch. This was the first crash of the port.
- External `Android/data/...` is a FUSE mount: reads work, but `chdir()` can
  fail. Pass the engine an absolute install path instead of relying on the CWD.
- Full-screen layout across notch/cutout devices: opt into
  `LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS` and edge-to-edge layout, and take the
  *actual* window size in pixels rather than a display metric.
