#!/bin/sh
# The same files, put into the system of an Android emulator: proves that Android accepts DottiOS as part of itself and starts with it.
# It is another processor and not a Galaxy A13, so it says nothing about Wi-Fi, calls, camera or touch on the phone.
P=com.ceonandi.dottios; BAD=0; ok(){ if [ "$1" = 0 ]; then echo "ok    $2"; else echo "FAIL  $2"; BAD=1; fi | tee -a out/checks.txt; }
up(){ adb wait-for-device; for i in $(seq 1 90); do [ "$(adb shell getprop sys.boot_completed | tr -d '\r')" = 1 ] && break; sleep 2; done; sleep 5; }
adb root; sleep 4; adb wait-for-device; adb remount; adb reboot; sleep 10; up; adb root; sleep 4; adb wait-for-device; adb remount; ok $? "system can be written in the emulator"
adb shell mkdir -p /system/priv-app/DottiOS; adb push DottiOS.apk /system/priv-app/DottiOS/DottiOS.apk; adb push a13/privapp-permissions-dottios.xml /system/etc/permissions/; adb push a13/dottios.sh /system/bin/dottios-home.sh
printf 'service dottioshome /system/bin/sh /system/bin/dottios-home.sh\n    user root\n    seclabel u:r:su:s0\n    disabled\n    oneshot\non property:sys.boot_completed=1\n    start dottioshome\n' > d.rc; adb push d.rc /system/etc/init/dottios.rc
adb shell "chmod 755 /system/priv-app/DottiOS /system/bin/dottios-home.sh; chmod 644 /system/priv-app/DottiOS/DottiOS.apk /system/etc/permissions/privapp-permissions-dottios.xml /system/etc/init/dottios.rc; restorecon -R /system/priv-app/DottiOS /system/etc/permissions /system/bin/dottios-home.sh /system/etc/init"
adb reboot; sleep 10; up; sleep 25
[ "$(adb shell getprop sys.boot_completed | tr -d '\r')" = 1 ]; ok $? "Android starts with DottiOS inside"
adb shell dumpsys package $P > out/package.txt; grep -q 'PRIVILEGED' out/package.txt; ok $? "DottiOS is a system app"; grep -q 'PACKAGE_USAGE_STATS: granted=true' out/package.txt; ok $? "its system permission is accepted"
adb shell cmd role get-role-holders android.app.role.HOME | tee out/home.txt | grep -q $P; ok $? "DottiOS is the home screen by itself"
adb shell input keyevent 3; sleep 6; adb exec-out screencap -p > out/first-start.png; adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity' | grep -q $P; ok $? "the phone starts in DottiOS"
adb logcat -d | grep -E "FATAL EXCEPTION|Fatal signal" > out/crash.txt; [ ! -s out/crash.txt ]; ok $? "no crash"; ! grep -q FAIL out/checks.txt
