#!/usr/bin/env bash
# Push a GameData directory to a connected device.
#
#   usage: push-gamedata.sh /path/to/GameData [external|internal]
#
# external (default): /sdcard/Android/data/<pkg>/files/GameData — plain adb push.
# internal:           <app>/files/GameData via run-as — needs a debuggable build,
#                     but lives on ext4 where chdir() works reliably (some devices
#                     refuse chdir() into the FUSE-backed external path).
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"
need adb

GD="${1:-}"
MODE="${2:-external}"
[ -n "$GD" ] && [ -d "$GD" ] || { echo "usage: $(basename "$0") /path/to/GameData [external|internal]"; exit 1; }

# The skirmish AI scripts are loose files of the install, easy to leave behind
# when copying only the .big archives.
if [ -z "$(find "$GD" -ipath '*/data/scripts/skirmishscripts.scb' -print -quit)" ]; then
	echo "WARNING: no Data/Scripts/SkirmishScripts.scb in $GD — the skirmish AI will not play."
	echo "         Copy Data\\Scripts from the Zero Hour install."
fi

case "$MODE" in
external)
	DEST="/sdcard/Android/data/$PKG/files/GameData"
	adb shell mkdir -p "$DEST"
	echo "=== pushing to $DEST ==="
	adb push "$GD/." "$DEST/" | tail -2
	;;
internal)
	echo "=== staging via /data/local/tmp (binary-safe) ==="
	adb shell run-as "$PKG" mkdir -p files/GameData
	adb shell rm -rf /data/local/tmp/gd && adb shell mkdir -p /data/local/tmp/gd
	find "$GD" -type f | while IFS= read -r f; do
		rel="${f#"$GD"/}"
		adb shell mkdir -p "/data/local/tmp/gd/$(dirname "$rel")"
		adb push "$f" "/data/local/tmp/gd/$rel" >/dev/null && echo "  $rel"
	done
	adb shell chmod -R a+r /data/local/tmp/gd
	adb shell "run-as $PKG sh -c 'cp -r /data/local/tmp/gd/. files/GameData/'"
	adb shell rm -rf /data/local/tmp/gd
	;;
*)
	echo "unknown mode: $MODE"; exit 1;;
esac

echo "=== verify ==="
if [ "$MODE" = internal ]; then
	adb shell "run-as $PKG sh -c 'ls files/GameData/*.big | wc -l; du -sh files/GameData'"
else
	adb shell "ls /sdcard/Android/data/$PKG/files/GameData/*.big | wc -l"
fi
echo "PUSH_DONE"
