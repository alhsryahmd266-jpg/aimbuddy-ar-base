#!/bin/sh
# Pristine upstream build: install, launch, screenshot app screens, download its own store model, start, consent, overlay.
set -eu
PKG=com.aimbuddy
APK=$(ls app/build/outputs/apk/release/*.apk | head -1)
mkdir -p gate
echo "UPSTREAM: apk $APK"
adb shell settings put global window_animation_scale 0
adb shell settings put global transition_animation_scale 0
adb shell settings put global animator_duration_scale 0
adb shell wm density 480
adb install -r -g "$APK"
adb shell appops set $PKG SYSTEM_ALERT_WINDOW allow
adb shell appops set $PKG PROJECT_MEDIA allow
adb shell svc power stayon true
adb shell input keyevent KEYCODE_WAKEUP
adb shell wm dismiss-keyguard
adb logcat -c
adb shell am start -W -n $PKG/com.aimbuddy.MainActivity
sleep 8
adb exec-out screencap -p > gate/up-01-models.png
adb shell input keyevent 4
sleep 4
adb exec-out screencap -p > gate/up-02-home.png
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
# Home screen has a Models row; open Models and get the second store model.
MODELS=$(find_center "Models" || true)
echo "UPSTREAM: models row: ${MODELS:-none}"
if [ -n "$MODELS" ]; then
    set -- $MODELS
    adb shell input tap "$1" "$2"
    sleep 4
fi
GET=$(find_center "Get" 2 || true)
echo "UPSTREAM: get button: ${GET:-none}"
if [ -n "$GET" ]; then
    set -- $GET
    adb shell input tap "$1" "$2"
    sleep 30
    adb exec-out screencap -p > gate/up-03-download.png
fi
adb shell input keyevent 4
sleep 3
adb shell input keyevent 4
sleep 3
adb exec-out screencap -p > gate/up-04-home-after.png
START=$(find_center "Start" || true)
echo "UPSTREAM: start button: ${START:-none}"
if [ -n "$START" ]; then
    set -- $START
    adb shell input tap "$1" "$2"
    sleep 6
    adb exec-out screencap -p > gate/up-05-after-start.png
    if adb shell dumpsys activity activities | grep -q MediaProjectionPermissionActivity; then
        CONSENT=$(find_center "Start now" || true)
        if [ -z "$CONSENT" ]; then CONSENT="1770 690"; fi
        set -- $CONSENT
        adb shell input tap "$1" "$2"
        sleep 10
    fi
    adb exec-out screencap -p > gate/up-06-overlay.png
fi
adb shell input keyevent KEYCODE_HOME
sleep 3
adb exec-out screencap -p > gate/up-07-launcher.png
adb logcat -d > gate/up-logcat.txt 2>/dev/null || true
grep -iE "AimBuddy|AssistService|OverlayController|AndroidRuntime|FATAL" gate/up-logcat.txt | tail -30 || true
echo "UPSTREAM: done"
