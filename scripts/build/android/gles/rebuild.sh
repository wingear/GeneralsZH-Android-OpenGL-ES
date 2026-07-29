#!/usr/bin/env bash
# Incremental rebuild of libmain.so + libd3d8_gles.so, staged into GENERALS_OUT.
# Fails loudly instead of staging stale artifacts (a silent stage cost hours once:
# the packaging step happily shipped the previous .so after a failed compile).
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
require_ndk
need cmake

[ -f "$GENERALS_BUILD/CMakeCache.txt" ] || { echo "not configured yet — run build-engine.sh"; exit 1; }

echo "=== building z_generals + d3d8_gles ($JOBS jobs) ==="
cmake --build "$GENERALS_BUILD" --target z_generals d3d8_gles -j "$JOBS" 2>&1 \
	| grep -E "error|FAILED|Linking|Building" | tail -20
rc=${PIPESTATUS[0]}
[ "$rc" = "0" ] || { echo "BUILD FAILED (rc=$rc) — nothing staged"; exit 1; }

ENGINE=$(find "$GENERALS_BUILD" -name libmain.so | head -1)
BACKEND=$(find "$GENERALS_BUILD" -name libd3d8_gles.so | head -1)
[ -n "$ENGINE" ]  || { echo "libmain.so not found in build tree"; exit 1; }
[ -n "$BACKEND" ] || { echo "libd3d8_gles.so not found in build tree"; exit 1; }

cp -f "$ENGINE"  "$GENERALS_OUT/libmain.so"
cp -f "$BACKEND" "$GENERALS_OUT/libd3d8_gles.so"
echo "staged -> $GENERALS_OUT"
ls -la "$GENERALS_OUT/libmain.so" "$GENERALS_OUT/libd3d8_gles.so"
echo "REBUILD OK"
