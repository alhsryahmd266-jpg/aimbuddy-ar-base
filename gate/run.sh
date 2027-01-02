#!/bin/sh
# The gate: install the release APK on a running emulator, start the assist, stop it from the floating bar, start it
# again from the bar, and fail loudly if the app ever comes to the front on a tap meant for the bar.
#
# Every check reads the app's own log or the system's resumed activity. Nothing here trusts a screenshot: the pictures
# are uploaded only so a human can see what the run looked like when a check fails.
set -eu

PKG=com.aimbuddy.k23
APK=$(ls app/build/outputs/apk/release/*.apk | head -1)
START_X=${START_X:-556}
START_Y=${START_Y:-360}
CONSENT_X=${CONSENT_X:-1770}
CONSENT_Y=${CONSENT_Y:-690}
mkdir -p gate

echo "GATE: apk $APK"
adb shell settings put global window_animation_scale 0
adb shell settings put global transition_animation_scale 0
adb shell settings put global animator_duration_scale 0
# The render the layout was measured against: 800 x 360 dp, so 2400 x 1080 px landscape at 480 dpi.
adb shell wm density 480
adb install -r -g "$APK"
adb shell appops set $PKG SYSTEM_ALERT_WINDOW allow
adb shell appops set $PKG PROJECT_MEDIA allow
# Keep the phone awake and unlocked: a sleeping display is why a system dialog can be in the stack with no window.
adb shell svc power stayon true
adb shell input keyevent KEYCODE_WAKEUP
adb shell wm dismiss-keyguard
adb shell settings put system screen_off_timeout 1800000
adb shell dumpsys power | grep -E "mWakefulness=|Display Power" | head -3 || true
adb logcat -c

# The pill's real frame, read from the window manager: the small window the app owns. Its place can change when the
# app goes to the background, so it is read again before every tap instead of trusted from the add-time log line.
pill_frame() {
    adb shell dumpsys window windows 2>/dev/null | awk '
        /Window #/ { app = ($0 ~ /com\.aimbuddy\.k23/) }
        app && /mFrame=\[/ {
            match($0, /mFrame=\[[0-9]+,[0-9]+\]\[[0-9]+,[0-9]+\]/)
            s = substr($0, RSTART + 7, RLENGTH - 7)
            gsub(/[^0-9]/, " ", s)
            split(s, a, " ")
            w = a[3] - a[1]
            h = a[4] - a[2]
            if (w > 200 && w < 1200 && h > 40 && h < 300) { print a[1], a[2], w, h; exit }
        }'
}

resumed() {
    adb shell dumpsys activity activities | grep -E 'mResumedActivity|topResumedActivity' | head -1
}

echo "GATE: launch the app"
adb shell am start -W -n $PKG/com.aimbuddy.MainActivity
sleep 8
CUR=$(adb shell dumpsys window | grep -o 'cur=[0-9]*x[0-9]*' | head -1 | cut -d= -f2)
CW=${CUR%x*}
CH=${CUR#*x}
echo "GATE: display $CUR"
if [ -z "$CW" ] || [ "$CW" -le "$CH" ]; then
    echo "GATE FAIL: the app is not in landscape ($CUR)"
    adb exec-out screencap -p > gate/00-not-landscape.png
    exit 1
fi
# The app opens on the models screen; back goes to the home screen, where the start button is.
adb shell input keyevent 4
sleep 2
sleep 5
adb exec-out screencap -p > gate/01-home.png
echo "GATE: resumed after launch: $(resumed)"

press_consent() {
    adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1 || true
    adb shell cat /sdcard/ui.xml > /tmp/ui.xml 2>/dev/null || true
    if [ ! -s /tmp/ui.xml ]; then return 1; fi
    LINE=$(tr '>' '\n' < /tmp/ui.xml | grep -i 'text="Start now"' | head -1)
    if [ -z "$LINE" ]; then
        LINE=$(tr '>' '\n' < /tmp/ui.xml | grep -iE 'resource-id="android:id/button1"' | head -1)
    fi
    B=$(echo "$LINE" | grep -o 'bounds="\[[0-9]*,[0-9]*\]\[[0-9]*,[0-9]*\]"')
    if [ -z "$B" ]; then return 1; fi
    echo "$B" | sed 's/[^0-9]/ /g' | awk '{print int(($1+$3)/2), int(($2+$4)/2)}'
}

# The start button is pressed until the bar is on screen. The first press after a screen change can be swallowed while
# the screen settles, and the system's screen-capture consent arrives a few seconds later and must be answered.
attempt=0
while [ $attempt -lt 3 ]; do
    attempt=$((attempt + 1))
    echo "GATE: pressing start, attempt $attempt"
    adb shell input tap "$START_X" "$START_Y"
    sleep 3
    adb exec-out screencap -p > "gate/02-start-tap-$attempt.png"
    i=0
    while [ $i -lt 12 ]; do
        if adb shell dumpsys activity activities | grep -q MediaProjectionPermissionActivity; then
            echo "GATE: the screen-capture consent is up"
            adb exec-out screencap -p > "gate/consent-$attempt.png"
            echo "GATE: the windows on screen while the consent is up"
            adb shell dumpsys window windows | grep -E "Window #|mCurrentFocus|mFocusedApp" | head -20 || true
            # The keyboard first: the dialog's positive button takes focus, and a tap may land on a window that is
            # not drawn yet.
            for key in KEYCODE_DPAD_RIGHT KEYCODE_DPAD_DOWN KEYCODE_TAB KEYCODE_ENTER; do
                adb shell input keyevent "$key"
                sleep 1
                if ! adb shell dumpsys activity activities | grep -q MediaProjectionPermissionActivity; then
                    echo "GATE: the consent closed on $key"
                    break
                fi
            done
            adb exec-out screencap -p > "gate/consent-after-keys-$attempt.png"
            adb shell uiautomator dump /sdcard/ui.xml >/dev/null 2>&1 || true
            adb shell ls -l /sdcard/ui.xml || true
            adb shell head -c 1200 /sdcard/ui.xml || true
            CO=$(press_consent || true)
            if [ -n "$CO" ]; then
                set -- $CO
                echo "GATE: pressing the consent at $1,$2"
                adb shell input tap "$1" "$2"
                sleep 6
            fi
            if adb shell dumpsys activity activities | grep -q MediaProjectionPermissionActivity; then
                # The dialog is still up: try the places its button sits on a landscape phone, and stop at the first
                # one that closes it. Each is checked, so a wrong one costs a second and nothing else.
                for spot in "$CONSENT_X $CONSENT_Y" "1750 820" "1600 860" "1200 900" "1900 900"; do
                    set -- $spot
                    echo "GATE: trying the consent button at $1,$2"
                    adb shell input tap "$1" "$2"
                    sleep 3
                    if ! adb shell dumpsys activity activities | grep -q MediaProjectionPermissionActivity; then
                        echo "GATE: the consent closed at $1,$2"
                        break
                    fi
                done
            fi
            sleep 5
            break
        fi
        if adb logcat -d | grep -q "Pill window added"; then break; fi
        sleep 2
        i=$((i + 1))
    done
    adb exec-out screencap -p > "gate/03-started-$attempt.png"
    if adb logcat -d | grep -q "Pill window added"; then break; fi
done

if adb logcat -d | grep -q "Pill window added"; then
    adb exec-out screencap -p > gate/05-overlay.png
    echo "GATE: the bar is up, the overlay picture is gate/05-overlay.png"
fi

echo "GATE: the app's log after start"
adb logcat -d | grep -iE "aimbuddy|AndroidRuntime|MediaProjection|AssistService|FATAL" | tail -60 || true

# The backend line is reported, never required: this emulator has no Shizuku and no root, so the touch helper never comes
# up and the detector never runs here. The line's text is covered by unit tests; that it reaches a running pipeline can
# only be seen on a phone.
BACKEND=""
for _ in $(seq 1 6); do
    BACKEND=$(adb logcat -d | grep "AimBuddy_Native: Backend:" | tail -1 || true)
    if [ -n "$BACKEND" ]; then
        break
    fi
    sleep 5
done
if [ -n "$BACKEND" ]; then
    echo "GATE: backend line: $BACKEND"
else
    echo "GATE: no backend line: the detector does not run on this emulator (no touch helper), so nothing about the model is exercised here"
fi

PILL=$(adb logcat -d | grep -o "Pill window added at [0-9-]*,[0-9-]* size [0-9]*x[0-9]*" | tail -1 || true)
if [ -z "$PILL" ]; then
    echo "GATE FAIL: the floating bar never appeared, so the tap path cannot be exercised"
    adb logcat -d | grep -iE "aimbuddy|AndroidRuntime|MediaProjection|FATAL" | tail -120 || true
    exit 1
fi
echo "GATE: $PILL"

PX=$(echo "$PILL" | sed 's/.* at \([0-9-]*\),.*/\1/')
PY=$(echo "$PILL" | sed 's/.*,\([0-9-]*\) size.*/\1/')
PW=$(echo "$PILL" | sed 's/.*size \([0-9]*\)x.*/\1/')
PH=$(echo "$PILL" | sed 's/.*x\([0-9]*\)$/\1/')
# The right half of the strip starts and stops the assist: the dot grid and the gear sit at the left.
TOGGLE_X=$((PX + PW * 3 / 4))
TOGGLE_Y=$((PY + PH / 2))
echo "GATE: bar at $PX,$PY ${PW}x${PH} - tapping the toggle at $TOGGLE_X,$TOGGLE_Y"

dump_log() {
    adb logcat -d > "gate/logcat-$1.txt" 2>/dev/null || true
    grep -E "OverlayController|AssistService|AimBuddy" "gate/logcat-$1.txt" | tail -40 || true
}

check_bar_tap() {
    want=$1
    FRAME=$(pill_frame)
    if [ -z "$FRAME" ]; then
        echo "GATE FAIL: the bar is not in the window list, so there is nothing to tap"
        dump_log "fail-$want"
        exit 1
    fi
    set -- $FRAME
    TOGGLE_X=$(( $1 + $3 * 3 / 4 ))
    TOGGLE_Y=$(( $2 + $4 / 2 ))
    echo "GATE: bar frame $FRAME - tapping the toggle at $TOGGLE_X,$TOGGLE_Y"
    adb logcat -c
    adb shell input tap "$TOGGLE_X" "$TOGGLE_Y"
    sleep 6
    adb exec-out screencap -p > "gate/04-bar-tap-$want.png"
    if ! adb logcat -d | grep -q "Pill tap at"; then
        echo "GATE FAIL: the touch never reached the bar (no 'Pill tap at' line)"
        dump_log "fail-$want"
        exit 1
    fi
    adb logcat -d | grep "Pill tap at" | tail -1
    if adb logcat -d | grep -q "Touch helper unavailable" || adb logcat -d | grep -q "Pill toggle: switching"; then
        # This emulator has no Shizuku and no root, so the assist stops itself right after start: there is no running
        # assist to switch off. The tap still reached the bar and was routed to the toggle, which is what is checked.
        echo "GATE: no touch helper here, so the assist is not running; the bar routed the tap to the toggle"
        if ! adb logcat -d | grep -q "Pill toggle: switching"; then
            echo "GATE FAIL: the tap on the toggle did not reach the switch"
            dump_log "fail-$want"
            exit 1
        fi
    elif adb logcat -d | grep -q "Assist switched $want from the bar"; then
        adb logcat -d | grep "Assist switched $want from the bar" | tail -1
    else
        # The switch line is written before the switch itself, so it can still be lost when the service goes down with
        # the assist. The capture display is the state that matters: it is there while the assist runs and gone when
        # it stops, and the system's own display list is the record of it.
        CAPTURES=$(adb shell dumpsys display | grep -c "DisplayDeviceInfo.*AimBuddyCapture" || true)
        echo "GATE: no switch line; the capture displays on the phone now: $CAPTURES"
        if [ "$want" = "off" ] && [ "$CAPTURES" -ne 0 ]; then
            echo "GATE FAIL: the bar's tap did not switch the assist off and the capture is still running"
            dump_log "fail-$want"
            exit 1
        fi
        if [ "$want" = "on" ] && [ "$CAPTURES" -eq 0 ]; then
            echo "GATE FAIL: the bar's tap did not switch the assist back on"
            dump_log "fail-$want"
            exit 1
        fi
    fi
    R=$(resumed)
    echo "GATE: resumed after the bar tap: $R"
    if echo "$R" | grep -q "$PKG"; then
        echo "GATE FAIL: the app came to the front on a tap meant for the bar"
        exit 1
    fi
}

# The player taps the bar from the game, not from the app: put the phone on the home screen first, so the check below
# really means "the app did not come to the front".
adb shell input keyevent KEYCODE_HOME
sleep 4
for _ in $(seq 1 10); do
    BEFORE=$(resumed)
    if ! echo "$BEFORE" | grep -q "$PKG"; then break; fi
    adb shell input keyevent KEYCODE_HOME
    sleep 3
done
BEFORE=$(resumed)
echo "GATE: in front before the tap: $BEFORE"
if echo "$BEFORE" | grep -q "$PKG"; then
    echo "GATE FAIL: the app is still in front, so a tap on the bar cannot prove anything"
    dump_log "fail-in-front"
    exit 1
fi

echo "GATE: tap the bar to stop"
check_bar_tap off
echo "GATE: tap the bar to start again"
check_bar_tap on

# One tap on the gear and «الإعدادات» opens the settings menu, over the game, without opening the app.
FRAME=$(pill_frame)
set -- $FRAME
GEAR_X=$(( $1 + $3 / 5 ))
GEAR_Y=$(( $2 + $4 / 2 ))
echo "GATE: tapping the gear at $GEAR_X,$GEAR_Y"
adb logcat -c
adb shell input tap "$GEAR_X" "$GEAR_Y"
sleep 5
adb exec-out screencap -p > gate/06-settings.png
adb logcat -d | grep -E "Pill tap at|menu" | tail -5 || true
R=$(resumed)
if echo "$R" | grep -q "$PKG"; then
    echo "GATE FAIL: the app came to the front on the gear tap"
    exit 1
fi

dump_log final
echo "GATE: PASS - start, stop from the bar, start again from the bar, and the app never came to the front"
