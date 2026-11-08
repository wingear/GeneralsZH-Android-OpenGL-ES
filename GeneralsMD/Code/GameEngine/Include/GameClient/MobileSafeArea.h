#pragma once

// GeneralsX @feature Codex 02/11/2026 Safe HUD bounds in game render pixels.
struct MobileSafeInsets { int left, top, right, bottom; };
struct MobileCutoutRect { int left, top, right, bottom; };
struct MobileCutouts { MobileCutoutRect rects[4]; int count; };
#if defined(__ANDROID__)
MobileSafeInsets getMobileSafeInsets(int renderWidth, int renderHeight);
MobileCutouts getMobileCutouts(int renderWidth, int renderHeight);
#else
inline MobileSafeInsets getMobileSafeInsets(int, int) { return {0, 0, 0, 0}; }
inline MobileCutouts getMobileCutouts(int, int) { return {}; }
#endif
