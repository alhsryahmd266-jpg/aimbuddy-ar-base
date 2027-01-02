#!/bin/sh
# K build: install, launch, get a store model, start, consent, screenshot the bar, tap the gear and the toggle.
set -eu
PKG=com.aimbuddy.k
APK=$(ls app/build/outputs/apk/release/*.apk | head -1)
mkdir -p gate
echo "K: apk $APK"
adb shell settings put global window_animation_scale 0
adb shell settings put global transition_animation_scale 0
adb shell settings put global animator_duration_scale 0
adb shell wm density 480
adb install -r -g "$APK"
sleep 4
adb shell appops set $PKG SYSTEM_ALERT_WINDOW allow || true
adb shell appops set $PKG PROJECT_MEDIA allow || true
adb shell svc power stayon true
adb shell input keyevent KEYCODE_WAKEUP
adb shell wm dismiss-keyguard
adb logcat -c
adb shell am start -W -n $PKG/com.aimbuddy.MainActivity
sleep 8
dump() { adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1 || true; adb shell cat /sdcard/ui.xml 2>/dev/null | tr '>' '\n' | grep -o 'text="[^"]*"' | grep -v 'text=""' | tr '\n' ' '; echo; }
shot() { adb exec-out screencap -p > "gate/$1"; echo "K: shot $1"; }
find_center() {
    adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1 || true
    adb shell cat /sdcard/ui.xml > /tmp/ui.xml 2>/dev/null || true
    [ -s /tmp/ui.xml ] || return 1
    LINE=$(tr '>' '\n' < /tmp/ui.xml | grep -i "text=\"$1\"" | sed -n "${2:-1}p")
    [ -n "$LINE" ] || return 1
    B=$(echo "$LINE" | grep -o 'bounds="\[[0-9]*,[0-9]*\]\[[0-9]*,[0-9]*\]"')
    [ -n "$B" ] || return 1
    echo "$B" | sed 's/[^0-9]/ /g' | awk '{print int(($1+$3)/2), int(($2+$4)/2)}'
}
tap_text() {
    C=$(find_center "$1" "${2:-1}" || true)
    if [ -n "$C" ]; then set -- $C; adb shell input tap "$1" "$2"; return 0; fi
    return 1
}
sleep 6
echo "K: screen 1"; dump
tap_text "Got it" || true
sleep 3
shot k-01-home.png
echo "K: screen 2"; dump
tap_text "Models" || true
sleep 5
shot k-02-models.png
echo "K: screen 3"; dump
tap_text "Get" 2 || tap_text "Get" 1 || true
sleep 5
shot k-03-get.png
echo "K: screen 4"; dump
sleep 40
shot k-04-downloaded.png
echo "K: screen 5"; dump
tap_text "Done" || true
sleep 3
adb shell input keyevent 4
sleep 4
shot k-05-back.png
echo "K: screen 6"; dump
tap_text "Got it" || true
sleep 3
shot k-06-home.png
echo "K: screen 7"; dump
SIZE=$(adb shell wm size | tr -d '\r' | sed -n 's/.*: \([0-9]*\)x\([0-9]*\).*/\1 \2/p')
set -- $SIZE; SW=$1; SH=$2
adb shell input tap $((SW / 2)) $((SH * 247 / 1000))
sleep 10
shot k-06-start.png
echo "K: screen 7"; dump
if adb shell dumpsys activity activities | grep -q MediaProjectionPermissionActivity; then
    C=$(find_center "Start now" || true)
    if [ -z "$C" ]; then C="1770 690"; fi
    set -- $C
    adb shell input tap "$1" "$2"
    sleep 12
fi
shot k-07-overlay.png
echo "K: screen 8"; dump
FRAME=$(adb shell dumpsys window windows 2>/dev/null | awk '
    /Window #/ { app = ($0 ~ /com\.aimbuddy\.k/) }
    app && /mFrame=\[/ {
        match($0, /mFrame=\[[0-9]+,[0-9]+\]\[[0-9]+,[0-9]+\]/)
        s = substr($0, RSTART + 7, RLENGTH - 7); gsub(/[^0-9]/, " ", s); split(s, a, " ")
        w = a[3] - a[1]; h = a[4] - a[2]
        if (w > 200 && w < 1200 && h > 40 && h < 400) { print a[1], a[2], w, h; exit }
    }')
echo "K: bar frame ${FRAME:-none}"
if [ -n "$FRAME" ]; then
    set -- $FRAME
    BX=$1; BY=$2; BW=$3; BH=$4
    echo "K: tapping the toggle"
    adb shell input tap $((BX + BW * 3 / 4)) $((BY + BH / 2))
    sleep 5
    shot k-08-toggle.png
    echo "K: tapping the gear"
    adb shell input tap $((BX + BW / 5)) $((BY + BH / 2))
    sleep 5
    shot k-09-settings.png
fi
adb shell input keyevent KEYCODE_HOME
sleep 3
adb exec-out screencap -p > gate/k-10-launcher.png
adb logcat -d -s OverlayController:I > gate/k-log.txt 2>/dev/null || true
cat gate/k-log.txt || true
adb logcat -d > gate/k-logcat.txt 2>/dev/null || true
grep -iE "OverlayController|AssistService|AimBuddy|AndroidRuntime|FATAL" gate/k-logcat.txt | tail -40 || true
echo "K: done"
