#!/bin/sh
# Pristine upstream build: install, launch, screenshot the app screen, tap Start, answer the screen-capture consent, screenshot the overlay.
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
echo "UPSTREAM: launch"
adb shell am start -W -n $PKG/com.aimbuddy.MainActivity
sleep 8
adb exec-out screencap -p > gate/up-01-app.png
find_text_center() {
    adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1 || true
    adb shell cat /sdcard/ui.xml > /tmp/ui.xml 2>/dev/null || true
    [ -s /tmp/ui.xml ] || return 1
    LINE=$(tr '>' '\n' < /tmp/ui.xml | grep -i "text=\"$1\"" | head -1)
    [ -n "$LINE" ] || return 1
    B=$(echo "$LINE" | grep -o 'bounds="\[[0-9]*,[0-9]*\]\[[0-9]*,[0-9]*\]"')
    [ -n "$B" ] || return 1
    echo "$B" | sed 's/[^0-9]/ /g' | awk '{print int(($1+$3)/2), int(($2+$4)/2)}'
}
START=$(find_text_center Start || true)
echo "UPSTREAM: start button at: ${START:-not found}"
if [ -n "$START" ]; then
    set -- $START
    adb shell input tap "$1" "$2"
    sleep 6
    adb exec-out screencap -p > gate/up-02-after-start.png
    if adb shell dumpsys activity activities | grep -q MediaProjectionPermissionActivity; then
        CONSENT=$(find_text_center "Start now" || true)
        if [ -z "$CONSENT" ]; then CONSENT="1770 690"; fi
        set -- $CONSENT
        adb shell input tap "$1" "$2"
        sleep 8
    fi
    adb exec-out screencap -p > gate/up-03-overlay.png
fi
adb shell input keyevent KEYCODE_HOME
sleep 3
adb exec-out screencap -p > gate/up-04-home.png
adb logcat -d > gate/up-logcat.txt 2>/dev/null || true
grep -iE "AimBuddy|AssistService|OverlayController|AndroidRuntime|FATAL" gate/up-logcat.txt | tail -40 || true
echo "UPSTREAM: done"
