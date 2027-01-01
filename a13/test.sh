#!/bin/sh
# The same files, put into the system of an Android emulator: proves that Android accepts DottiOS as part of itself, starts with it,
# and that somebody who flashed 0.6 can go on to the new version, either with the APK or with a new image, without losing anything.
# It is another processor and not a Galaxy A13, so it says nothing about Wi-Fi, calls, camera or touch on the phone.
P=com.ceonandi.dottios; BAD=0; K=3; H=800; S=/sdcard
say(){ echo "$1" | tee -a out/checks.txt; }
ok(){ if [ "$1" = 0 ]; then say "ok    $2"; else say "FAIL  $2"; BAD=1; fi; }
up(){ adb wait-for-device; for i in $(seq 1 90); do [ "$(adb shell getprop sys.boot_completed | tr -d '\r')" = 1 ] && break; sleep 2; done; sleep 5; }
su_(){ adb root; sleep 4; adb wait-for-device; }
tap(){ adb shell input tap $(($1*K)) $(($2*K)); sleep ${3:-1}; }
swipe(){ adb shell input swipe $(($1*K)) $(($2*K)) $(($3*K)) $(($4*K)) ${5:-200}; sleep 1.5; }
shot(){ adb exec-out screencap -p > out/$1.png; }
where(){ for d in 1 2 3 4; do adb shell rm -f $S/u.xml; adb shell uiautomator dump $S/u.xml > /dev/null 2>&1; adb exec-out cat $S/u.xml > /tmp/u.xml; grep -q '<node' /tmp/u.xml && break; done; grep -qi "$1" /tmp/u.xml; }
unl(){ where "Swipe up to open" && swipe 180 600 180 250; true; }
open(){ swipe 180 300 180 520 180; sleep 1; adb shell input text "$1"; sleep 1.5; adb shell input keyevent 66; sleep 3; }
fresh(){ adb shell am force-stop $P; adb shell am start -W -n $P/.Host > /dev/null; sleep 11; unl; sleep 1; }
ver(){ adb shell dumpsys package $P | grep -m1 versionName | tr -d ' \r'; }
put(){ adb push $1 /system/priv-app/DottiOS/DottiOS.apk; adb shell "chmod 755 /system/priv-app/DottiOS; chmod 644 /system/priv-app/DottiOS/DottiOS.apk; restorecon -R /system/priv-app/DottiOS"; }
adb shell getprop ro.build.version.release | tee out/android.txt
su_; adb remount; adb reboot; sleep 10; up; su_; adb remount; ok $? "system can be written in the emulator"
adb shell settings put secure immersive_mode_confirmations confirmed; adb shell settings put global dottios_reader 1; adb shell svc power stayon true
adb shell mkdir -p /system/priv-app/DottiOS; put old.apk; adb push a13/privapp-permissions-dottios.xml /system/etc/permissions/; adb push a13/dottios.sh /system/bin/dottios-home.sh
printf 'service dottioshome /system/bin/sh /system/bin/dottios-home.sh\n    user root\n    seclabel u:r:su:s0\n    disabled\n    oneshot\non property:sys.boot_completed=1\n    start dottioshome\n' > d.rc; adb push d.rc /system/etc/init/dottios.rc
adb shell "chmod 755 /system/bin/dottios-home.sh; chmod 644 /system/etc/permissions/privapp-permissions-dottios.xml /system/etc/init/dottios.rc; restorecon -R /system/etc/permissions /system/bin/dottios-home.sh /system/etc/init"
adb reboot; sleep 10; up; sleep 25
[ "$(adb shell getprop sys.boot_completed | tr -d '\r')" = 1 ]; ok $? "Android starts with the older DottiOS inside"; say "      $(ver)"
# a person who uses the older one: through the welcome, then a note
adb shell input keyevent 3; sleep 6; shot old-first-start
tap 180 $((H-128)) 2; for i in 1 2 3 4; do tap 180 $((H-52)) 1.5; done; tap 180 $((H-332)) 1.5; tap 180 $((H-44)) 1.5; tap 180 $((H-33)) 1.5; tap 180 $((H-74)) 2; shot old-after-welcome; tap 180 $((H-36)) 2
fresh; shot old-home; open notes; tap 300 $((H-86)) 2; adb shell input text "Flashed%skeeps%sthis"; sleep 2; swipe 180 $((H-6)) 180 400 250; sleep 3; fresh; open notes; shot old-note; where "Flashed keeps this"; ok $? "a note is written in the older, built-in DottiOS"
# 1: the APK as an update of the built-in app
adb install -r DottiOS.apk; ok $? "the new APK installs over the built-in one"; say "      $(ver)"; adb shell dumpsys package $P > out/package-updated.txt; grep -q UPDATED_SYSTEM_APP out/package-updated.txt; ok $? "and it is still part of the system"
fresh; shot updated-home; open notes; shot updated-note; where "Flashed keeps this"; ok $? "the note is still there after the APK"
# 2: a new image over the old one, data kept
su_; adb remount; put DottiOS.apk; adb reboot; sleep 10; up; sleep 25
[ "$(adb shell getprop sys.boot_completed | tr -d '\r')" = 1 ]; ok $? "Android starts with the new DottiOS inside"; say "      $(ver)"
adb shell dumpsys package $P > out/package.txt; grep -q 'PRIVILEGED' out/package.txt; ok $? "DottiOS is a system app"; grep -q 'PACKAGE_USAGE_STATS: granted=true' out/package.txt; ok $? "its system permission is accepted"
adb shell cmd role get-role-holders android.app.role.HOME | tee out/home.txt | grep -q $P; ok $? "DottiOS is the home screen by itself"
adb shell cmd role get-role-holders android.app.role.DIALER | tee out/dialer.txt | grep -q . && ! grep -q $P out/dialer.txt; ok $? "Android's own phone app is still there and is the phone app"
adb shell input keyevent 3; sleep 10; shot first-start; adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity' | grep -q $P; ok $? "the phone starts in DottiOS"
fresh; open notes; shot image-note; where "Flashed keeps this"; ok $? "the note is still there after a new image"
fresh; open settings; shot settings; adb shell appops get $P WRITE_SETTINGS | tee -a out/package.txt
adb logcat -d | grep -E -A3 'FATAL EXCEPTION|Fatal signal|ANR in ' | grep -E 'com\.ceonandi|nandi\.dottios' > out/crash.txt; [ ! -s out/crash.txt ]; ok $? "no crash"; exit $BAD
