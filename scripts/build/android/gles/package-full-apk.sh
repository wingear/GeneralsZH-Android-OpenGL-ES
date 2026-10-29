#!/usr/bin/env bash
# Bundle a GameData directory into the APK as Stored assets, so the app
# self-extracts it on first launch (see gx_extract_gamedata in SDL3Main.cpp).
# Result: one file to install, no manual copying to Android/data.
#
#   usage: package-full-apk.sh /path/to/GameData
#
# ############################################################################
# #  The resulting APK CONTAINS THE GAME'S COPYRIGHTED DATA FILES.           #
# #  It is a convenience for YOUR OWN devices and YOUR OWN legally obtained  #
# #  copy of the game. DO NOT REDISTRIBUTE IT.                               #
# ############################################################################
#
# Assets are appended with zip -0 to the already-built APK rather than going
# through apktool: a ~1.7 GB decode/rebuild cycle is pointless and slow.
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
need zip
need zipalign
need apksigner

SRC_APK="${SRC_APK:-$GENERALS_OUT/GeneralsZH-gles.apk}"
GD="${1:-}"
WORK="$GENERALS_OUT/fullapk-work"
OUT="$GENERALS_OUT/GeneralsZH-full.apk"

[ -n "$GD" ] || { echo "usage: $(basename "$0") /path/to/GameData"; exit 1; }
[ -d "$GD" ] || { echo "GameData directory not found: $GD"; exit 1; }
[ -f "$SRC_APK" ] || { echo "APK not found: $SRC_APK — run package-apk.sh first"; exit 1; }

echo "=== manifest + staging from $GD ==="
rm -rf "$WORK"
mkdir -p "$WORK/assets/GameData"
( cd "$GD" && find . -type f | sed 's|^\./||' | sort | while IFS= read -r f; do
		printf '%s\t%s\n' "$(stat -c%s "$f")" "$f"
	done ) > "$WORK/assets/GameData/manifest.txt"
echo "files: $(wc -l < "$WORK/assets/GameData/manifest.txt")"

( cd "$GD" && find . -type f | sed 's|^\./||' ) | while IFS= read -r f; do
	mkdir -p "$WORK/assets/GameData/$(dirname "$f")"
	cp "$GD/$f" "$WORK/assets/GameData/$f"
done

echo "=== appending assets (Stored) ==="
rm -f "$OUT" "$GENERALS_OUT"/GeneralsZH-full-{unsigned,aligned}.apk
cp "$SRC_APK" "$GENERALS_OUT/GeneralsZH-full-unsigned.apk"
( cd "$WORK" && zip -0 -X -r "$GENERALS_OUT/GeneralsZH-full-unsigned.apk" assets ) | tail -1

echo "=== align + sign ==="
zipalign -f -p 4 "$GENERALS_OUT/GeneralsZH-full-unsigned.apk" "$GENERALS_OUT/GeneralsZH-full-aligned.apk"
zipalign -c -p 4 "$GENERALS_OUT/GeneralsZH-full-aligned.apk" && echo "ZIPALIGN OK"
apksigner sign --ks "$KEYSTORE" --ks-pass "pass:$KEYSTORE_PASS" \
	--ks-key-alias "$KEY_ALIAS" --key-pass "pass:$KEY_PASS" \
	--out "$OUT" "$GENERALS_OUT/GeneralsZH-full-aligned.apk" 2>&1 | tail -3
apksigner verify "$OUT" 2>&1 | tail -2 && echo "SIGN OK"
rm -f "$GENERALS_OUT"/GeneralsZH-full-{unsigned,aligned}.apk
rm -rf "$WORK"
ls -la "$OUT"
echo "FULL_APK_DONE  (contains game data — do not redistribute)"
