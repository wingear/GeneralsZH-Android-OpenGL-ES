#!/usr/bin/env bash
# Repackage a base APK with the freshly built libraries:
#   * libmain.so + libd3d8_gles.so swapped in
#   * android:debuggable="true"  (enables run-as → internal storage)
#   * GXFullscreen theme         (cutout + edge-to-edge layout, see below)
# then re-align and re-sign. Output: $GENERALS_OUT/GeneralsZH-gles.apk
#
# The base APK supplies the Java/SDL activity and the prebuilt SDL3 / OpenAL /
# DXVK / FreeType libraries; point BASE_APK at an upstream release APK.
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
need java
need zip
need zipalign
need apksigner

APKTOOL="${APKTOOL:-$GENERALS_OUT/apktool.jar}"
APKTOOL_VER="${APKTOOL_VER:-2.10.0}"
WORK="$GENERALS_OUT/apk-decoded"
OUT="$GENERALS_OUT/GeneralsZH-gles.apk"

[ -f "$BASE_APK" ] || { echo "base APK not found: $BASE_APK (set BASE_APK)"; exit 1; }
[ -f "$GENERALS_OUT/libmain.so" ] || { echo "no staged libmain.so — run rebuild.sh"; exit 1; }

if [ ! -f "$APKTOOL" ]; then
	echo "=== fetching apktool $APKTOOL_VER ==="
	curl -sL -o "$APKTOOL" \
		"https://github.com/iBotPeaches/Apktool/releases/download/v$APKTOOL_VER/apktool_$APKTOOL_VER.jar" || exit 1
fi

echo "=== decode (resources only, -s) ==="
rm -rf "$WORK"
java -jar "$APKTOOL" d -f -s "$BASE_APK" -o "$WORK" 2>&1 | tail -3

# GeneralsX @build Codex 08/11/2026 Keep Android package metadata and
# redistributable menu overlays in release APKs, not only on a developer phone.
if [ -n "${RELEASE_VERSION:-}" ]; then
	: "${RELEASE_VERSION_CODE:?set a monotonically increasing Android version code}"
	[[ "$RELEASE_VERSION" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] || exit 1
	[[ "$RELEASE_VERSION_CODE" =~ ^[0-9]+$ ]] || exit 1
	sed -i "s/^  versionName:.*/  versionName: $RELEASE_VERSION/; s/^  versionCode:.*/  versionCode: $RELEASE_VERSION_CODE/" "$WORK/apktool.yml"
fi

# The existing startup extractor installs this manifest beside the user's data.
# Only project UI overlays are bundled; retail archives are never included.
mkdir -p "$WORK/assets/GameData"
: > "$WORK/assets/GameData/manifest.txt"
for overlay in Window/Menus/SoloAchievements.wnd Data/INI/WindowTransitions/SoloAchievements.ini Art/Textures/SAMobileLeftHUD2.tga; do
	source_overlay="$GENERALS_SRC/GeneralsZH/$overlay"
	[ -f "$source_overlay" ] || { echo "missing UI overlay: $source_overlay"; exit 1; }
	mkdir -p "$WORK/assets/GameData/$(dirname "$overlay")"
	cp "$source_overlay" "$WORK/assets/GameData/$overlay"
	printf '%s\t%s\n' "$(wc -c < "$source_overlay")" "$overlay" >> "$WORK/assets/GameData/manifest.txt"
done

echo "=== android:debuggable=true ==="
grep -q 'android:debuggable' "$WORK/AndroidManifest.xml" \
	&& sed -i 's/android:debuggable="[^"]*"/android:debuggable="true"/' "$WORK/AndroidManifest.xml" \
	|| sed -i 's/<application /<application android:debuggable="true" /' "$WORK/AndroidManifest.xml"

echo "=== GXFullscreen theme ==="
# Before Android 15 the system does not hand the window the whole screen by
# default: MIUI on a Redmi Note 11S gave 2307x943 instead of 2400x1080 (cutout
# 93px + system bars 137px deducted) and the game rendered shifted down with a
# black band on top. shortEdges lays the window out under the cutout (API 27+);
# the translucent bar flags force edge-to-edge layout (SDL hides the bars anyway
# via immersive mode). On Android 15+ this is already the default behaviour.
# A base APK produced by this script already carries the style; adding it twice
# makes aapt2 fail with "duplicate value for resource 'style/GXFullscreen'".
grep -q 'name="GXFullscreen"' "$WORK/res/values/styles.xml" || \
sed -i 's#</resources>#    <style name="GXFullscreen" parent="@android:style/Theme.DeviceDefault.NoActionBar.Fullscreen">\n        <item name="android:windowLayoutInDisplayCutoutMode">shortEdges</item>\n        <item name="android:windowTranslucentStatus">true</item>\n        <item name="android:windowTranslucentNavigation">true</item>\n    </style>\n</resources>#' "$WORK/res/values/styles.xml"
sed -i 's#android:theme="@android:style/Theme.DeviceDefault.NoActionBar.Fullscreen"#android:theme="@style/GXFullscreen"#g' "$WORK/AndroidManifest.xml"
grep -q 'GXFullscreen' "$WORK/AndroidManifest.xml" && grep -q 'GXFullscreen' "$WORK/res/values/styles.xml" \
	|| { echo "ERROR: GXFullscreen theme was not applied"; exit 1; }

echo "=== swapping libraries ==="
cp -f "$GENERALS_OUT/libmain.so" "$WORK/lib/arm64-v8a/libmain.so"
cp -f "$GENERALS_OUT/libd3d8_gles.so" "$WORK/lib/arm64-v8a/libd3d8_gles.so"

echo "=== rebuild ==="
rm -f "$GENERALS_OUT"/GeneralsZH-gles-{unsigned,aligned}.apk "$OUT"
java -jar "$APKTOOL" b "$WORK" -o "$GENERALS_OUT/GeneralsZH-gles-unsigned.apk" --use-aapt2 2>&1 | tail -4
[ "${PIPESTATUS[0]}" = "0" ] || { echo "ERROR: apktool build failed"; exit 1; }

# apktool preserves Stored only for files that were already in the source APK;
# NEW .so files get deflated and installation fails with
# INSTALL_FAILED_INVALID_APK (res=-2) because extractNativeLibs="false" requires
# them uncompressed. Re-add with zip -0.
zip -d "$GENERALS_OUT/GeneralsZH-gles-unsigned.apk" lib/arm64-v8a/libd3d8_gles.so >/dev/null 2>&1
( cd "$WORK" && zip -0 -X "$GENERALS_OUT/GeneralsZH-gles-unsigned.apk" lib/arm64-v8a/libd3d8_gles.so >/dev/null )

echo "=== align + sign ==="
zipalign -f -p 4 "$GENERALS_OUT/GeneralsZH-gles-unsigned.apk" "$GENERALS_OUT/GeneralsZH-gles-aligned.apk"
zipalign -c -p 4 "$GENERALS_OUT/GeneralsZH-gles-aligned.apk" && echo "ZIPALIGN OK"
apksigner sign --ks "$KEYSTORE" --ks-pass "pass:$KEYSTORE_PASS" \
	--ks-key-alias "$KEY_ALIAS" --key-pass "pass:$KEY_PASS" \
	--out "$OUT" "$GENERALS_OUT/GeneralsZH-gles-aligned.apk" 2>&1 | tail -3
apksigner verify "$OUT" 2>&1 | tail -2 && echo "SIGN OK"
rm -f "$GENERALS_OUT"/GeneralsZH-gles-{unsigned,aligned}.apk
ls -la "$OUT"
echo "PACKAGE_DONE"
