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
# the storage is ready some time after the system says it has started
for i in $(seq 1 60); do adb shell "echo a > $S/Download/.t && rm $S/Download/.t" 2>/dev/null && break; sleep 2; done; sleep 15
for i in 1 2 3; do F=0; for d in DCIM Download Pictures Documents Music; do adb push /tmp/ph/$d $S/ > /dev/null || F=1; done; [ $F = 0 ] && break; sleep 10; done; ok $F "sample files copied"
adb logcat -c
adb install -r results/DottiOS.apk; ok $? "installs"
adb shell am start -W -n $P/.Host; sleep 6; shot welcome
tap 180 $((H-128)) 2; for i in 1 2 3 4; do tap 180 $((H-52)) 1.5; done; tap 180 $((H-290)) 1.5; tap 180 $((H-44)) 1.5; tap 180 $((H-33)) 1.5; tap 180 $((H-74)) 2; shot why
tap 180 $((H-104)) 4; shot android-page
adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity' | tee $O/top.txt; grep -qi settings $O/top.txt; ok $? "Allow access opens Android's settings page"
adb shell input keyevent 4; sleep 3; shot media-question
adb shell input keyevent 4; sleep 2; adb shell am start -n $P/.Host; sleep 2; open files; shot files-refused; home
adb shell pm grant $P android.permission.READ_MEDIA_IMAGES; adb shell pm grant $P android.permission.READ_MEDIA_VIDEO; sleep 1; adb shell am force-stop $P; sleep 1; adb shell am start -W -n $P/.Host; sleep 6; swipe 180 600 180 250; open files; shot photos-only; home; open pics; sleep 2; shot photos-only-pics; home
adb shell appops set --uid $P MANAGE_EXTERNAL_STORAGE allow; adb shell am force-stop $P; sleep 1; adb shell am start -W -n $P/.Host; sleep 9; swipe 180 600 180 250; shot home
open pics; sleep 4; shot pics; tap 180 131 3; shot albums; tap 97 240 2; shot album; tap 72 190 3; shot photo; adb shell input keyevent 4; sleep 1; adb shell input keyevent 4; sleep 1; tap 72 131 2
# a new photo has to show up by itself
adb push /tmp/ph/Pictures/Instagram/insta.jpg $S/DCIM/Camera/20270101_090000.jpg > /dev/null; adb shell touch $S/DCIM/Camera/20270101_090000.jpg; adb shell am broadcast -a android.intent.action.MEDIA_SCANNER_SCAN_FILE -d file://$S/DCIM/Camera/20270101_090000.jpg > /dev/null; adb shell content call --method scan_file --uri content://media --arg /storage/emulated/0/DCIM/Camera/20270101_090000.jpg > /dev/null 2>&1; sleep 8; shot new-photo; home
open files; shot files; home; open holiday; shot download
# delete a file the way a person does: it must ask, and it must go to the bin
adb shell ls $S/Download | tee $O/download-before.txt
tap 318 235 1; shot selected; tap 318 $((H-60)) 1; shot asks; adb shell ls $S/Download/holiday.txt > /dev/null; ok $? "nothing is deleted before the yes"
tap 270 $((H-70)) 2; shot deleted; adb shell ls $S/DottiOS/Trash/holiday.txt > /dev/null; ok $? "deleted file is in the bin"
home; open files; adb shell input keyevent 4; sleep 1; adb shell input keyevent 4; sleep 1; shot files-home; tap 300 450 2; shot bin; tap 150 169 1; tap 95 $((H-54)) 2; shot restored; adb shell ls $S/Download/holiday.txt > /dev/null; ok $? "and can be put back"
adb shell find $S/DCIM $S/Pictures -type f | sort | md5sum > /tmp/after.txt; adb shell find $S/DCIM $S/Pictures -name '*.jpg' | wc -l | tee -a $O/checks.txt
home; open video; sleep 2; shot videos; tap 180 160 6; shot video-playing; tap 180 300 1; shot video-controls; adb shell input keyevent 4; sleep 1; home
open music; tap 180 200 4; shot music; home; open settings; shot settings; home
# the real web, drawn by NetSurf
open dottisearch; shot search-start; tap 120 63 1; adb shell input text "netsurf%sbrowser"; sleep 1; adb shell input keyevent 66; sleep 12; shot search-results; tap 100 330 8; shot search-opened; swipe 180 600 180 250; sleep 1; shot search-scrolled
web(){ tap 120 63 1; adb shell input text "$1"; sleep 1; adb shell input keyevent 66; sleep ${3:-12}; shot "web-$2"; }
web en.wikipedia.org/wiki/Frog wikipedia; web www.netsurf-browser.org netsurf; web lite.cnn.com cnn; web example.com example 6; web www.mojeek.com/search?q=budapest mojeek; web expired.badssl.com badcert 8; web www.youtube.com youtube
adb logcat -d | grep -c 'Fatal signal' ; home
# data has to survive an update
open notes; tap 300 $((H-86)) 2; adb shell input text "Survives"; sleep 2; home; sleep 2
adb shell input keyevent 3; sleep 2; adb install -r results/DottiOS.apk > /dev/null; ok $? "installs over the old version"; adb shell am start -W -n $P/.Host; sleep 7; swipe 180 600 180 250; open notes; shot notes-after-update
adb shell dumpsys meminfo $P | grep -E 'TOTAL|Native Heap' | head -3 | tee -a $O/checks.txt
adb shell dumpsys role 2>/dev/null | grep -A2 HOME | head -4 >> $O/checks.txt
adb shell cmd role add-role-holder --user 0 android.app.role.HOME $P 0; sleep 2; adb shell input keyevent 3; sleep 3; shot as-home-screen; open files; shot home-screen-still-works; home; adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity' | grep -q $P; ok $? "works as the home screen"
adb shell cmd role add-role-holder --user 0 android.app.role.HOME com.google.android.apps.nexuslauncher 0; sleep 2; adb shell input keyevent 3; sleep 3; shot android-home-again; adb shell am start -n $P/.Host; sleep 3; open calc; shot back-again; home; open music; sleep 1; shot music-still-there
adb logcat -d > $O/logcat-full.txt; grep -E 'DottiOS|dottios|AndroidRuntime|DEBUG   |libc    ' $O/logcat-full.txt | tail -400 > $O/logcat.txt; rm $O/logcat-full.txt
! grep -E 'FATAL EXCEPTION|Fatal signal|JNI DETECTED|ANR in com.ceonandi' $O/logcat.txt; ok $? "no crash"
adb shell pidof $P > /dev/null; ok $? "still running at the end"
exit $BAD
