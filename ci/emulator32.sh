#!/bin/sh
# Drives the app in an emulator with taps, like a person, and keeps a screenshot of every step
P=com.ceonandi.dottios; S=/sdcard; O=results; BAD=0; N=10; mkdir -p $O
say(){ echo "$1" | tee -a $O/checks.txt; }
ok(){ if [ "$1" = 0 ]; then say "ok    $2"; else say "FAIL  $2"; BAD=1; fi; }
K=3; H=800; ADB=$(command -v adb)
adb(){ timeout 90 "$ADB" "$@" < /dev/null; }        # no single step may hang the build
tap(){ adb shell input tap $(($1*K)) $(($2*K)); sleep ${3:-1}; }
swipe(){ adb shell input swipe $(($1*K)) $(($2*K)) $(($3*K)) $(($4*K)) ${5:-200}; sleep 1.2; }
shot(){ N=$((N+1)); echo "$(date +%T) $1" >> $O/steps.txt; adb exec-out screencap -p > $O/$N-$1.png; }
home(){ swipe 180 $((H-6)) 180 400 250; sleep 1; }
open(){ swipe 180 300 180 520 180; adb shell input text "$1"; sleep 1; adb shell input keyevent 66; sleep 2; }
adb shell settings put secure immersive_mode_confirmations confirmed
adb shell wm size
adb shell settings put global hide_error_dialogs 1
adb shell settings put global dottios_reader 1       # DottiOS then tells the words on its screen, so this script can read them
where(){ adb shell uiautomator dump $S/u.xml > /dev/null 2>&1; adb exec-out cat $S/u.xml > /tmp/u.xml; python3 - "$1" <<'PY'
import re,sys
t=open('/tmp/u.xml',encoding='utf8',errors='ignore').read()
for n in re.findall(r'<node[^>]*>',t):
    if re.search(r'(text|content-desc)="[^"]*'+re.escape(sys.argv[1]),n,re.I):
        a=list(map(int,re.findall(r'\d+',re.search(r'bounds="([^"]*)"',n).group(1)))); print((a[0]+a[2])//2,(a[1]+a[3])//2); break
PY
}
press(){ XY=$(where "$1"); for j in 1 2 3 4 5; do [ -n "$XY" ] && break; swipe 180 600 180 330 400; sleep 1; XY=$(where "$1"); done; [ -n "$XY" ] || { say "      (no \"$1\" on the screen)"; return 1; }; adb shell input tap $XY; sleep ${2:-1.5}; }
see(){ [ -n "$(where "$1")" ]; ok $? "$2"; }
fresh(){ adb shell am force-stop $P; adb shell am start -W -n $P/.Host > /dev/null; sleep 5; unl; sleep 1; }
unl(){ if [ -n "$(where "Swipe up to open")" ]; then swipe 180 600 180 250; fi; }
# the 32-bit ARM half of the app, the one the Galaxy A13 uses. Android 11's emulator can run ARM code
adb shell getprop ro.product.cpu.abilist | tee -a $O/checks.txt
for i in $(seq 1 60); do adb shell "echo a > $S/Download/.t && rm $S/Download/.t" 2>/dev/null && break; sleep 2; done; sleep 10
for d in DCIM Download Pictures Documents Music; do adb push /tmp/ph/$d $S/ > /dev/null; done
adb logcat -G 16M; adb logcat -c
if [ -f /tmp/old.apk ]; then adb install --abi armeabi-v7a /tmp/old.apk; ok $? "0.6 as a 32-bit app"; adb shell am start -W -n $P/.Host; sleep 12; tap 180 $((H-128)) 3; for i in 1 2 3 4; do tap 180 $((H-52)) 2; done; tap 180 $((H-332)) 2; tap 180 $((H-44)) 2; tap 180 $((H-33)) 2; tap 180 $((H-74)) 3; tap 180 $((H-104)) 4; adb shell input keyevent 4; sleep 2; adb shell input keyevent 4; sleep 2; adb shell am start -n $P/.Host > /dev/null; fresh; open notes; tap 300 $((H-86)) 2; adb shell input text "Thirtytwo"; sleep 2; home; sleep 2; shot old; fi
adb install -r --abi armeabi-v7a results/DottiOS.apk; ok $? "0.7 as a 32-bit app, over 0.6"; adb shell dumpsys package $P | grep -m1 primaryCpuAbi | tee -a $O/checks.txt | grep -q armeabi-v7a; ok $? "it really runs as 32-bit"
adb shell appops set --uid $P MANAGE_EXTERNAL_STORAGE allow; fresh; sleep 4; shot home; see "DottiNotes" "the home screen is there"; open notes; shot notes; see "Thirtytwo" "the note from 0.6 is still there"; home
open files; shot files; home; open pics; sleep 3; shot pics; home; swipe 330 6 330 500; shot control-centre; home; swipe 120 6 120 560; shot notification-centre; home; open settings; shot settings; press "Icons" 2; shot icons; home; open calc; shot calc; home; open dotticlock; shot clock; home; open music; tap 180 200 4; shot music; tap 180 640 1; home; open dotticamera; sleep 5; shot camera; home
adb logcat -d | grep 'glass:' | tee -a $O/checks.txt; adb logcat -d > /tmp/l.txt; grep -E 'DottiOS|dottios|AndroidRuntime|DEBUG   |libc    ' /tmp/l.txt | tail -400 > $O/logcat.txt
! grep -E 'FATAL EXCEPTION|Fatal signal|JNI DETECTED|ANR in com.ceonandi' $O/logcat.txt; ok $? "no crash"; adb shell pidof $P > /dev/null; ok $? "still running at the end"
exit $BAD
