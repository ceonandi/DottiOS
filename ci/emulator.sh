#!/bin/sh
# Drives the app in an emulator with taps, like a person, and keeps a screenshot of every step.
# HALF=1 runs the older tests, HALF=2 the ones of 0.7, each in its own emulator at the same time. Without it everything runs in a row.
[ "$HALF" = 2 ] && : > ci/quick
P=com.ceonandi.dottios; S=/sdcard; O=results; BAD=0; N=10; mkdir -p $O
say(){ echo "$1" | tee -a $O/checks.txt; }
ok(){ if [ "$1" = 0 ]; then say "ok    $2"; else say "FAIL  $2"; BAD=1; fi; }
K=3; H=800; ADB=$(command -v adb)
adb(){ timeout 90 "$ADB" "$@" < /dev/null; }        # no single step may hang the build
tap(){ adb shell input tap $(($1*K)) $(($2*K)); sleep ${3:-1}; }
swipe(){ adb shell input swipe $(($1*K)) $(($2*K)) $(($3*K)) $(($4*K)) ${5:-200}; sleep 1.2; }
shot(){ N=$((N+1)); echo "$(date +%T) $1" >> $O/steps.txt; adb exec-out screencap -p > $O/$N-$1.png; }
home(){ swipe 180 $((H-6)) 180 400 250; sleep 1; }
find1(){ swipe 180 300 180 520 180; sleep 1; adb shell input text "$1"; sleep 1.5; adb shell input keyevent 66; sleep 2.5; }      # for 0.6, which writes nothing to the log
# finds an app by its name and opens it. DottiOS writes "app <number>" to the log when one opens; without that it is tried again
open(){ for z in 1 2 3; do adb shell log -t DottiTest mark; swipe 180 300 180 520 180; sleep 1; adb shell input text "$1"; sleep 1.5; adb shell input keyevent 66; sleep 2.5; adb logcat -d -s DottiOS:I DottiTest:I | awk '/DottiTest/{n=0} /DottiOS *: app /{n=1} END{exit !n}' && return 0; echo "once more: $1" >> $O/steps.txt; home; done; }
adb shell settings put secure immersive_mode_confirmations confirmed
adb shell wm size
adb shell settings put global hide_error_dialogs 1
adb shell settings put global dottios_reader 1       # DottiOS then tells the words on its screen, so this script can read them
where(){ for d in 1 2 3 4; do adb shell rm -f $S/u.xml; adb shell uiautomator dump $S/u.xml > /dev/null 2>&1; adb exec-out cat $S/u.xml > /tmp/u.xml; grep -q '<node' /tmp/u.xml && break; done; python3 - "$1" <<'PY'
import re,sys
t=open('/tmp/u.xml',encoding='utf8',errors='ignore').read()
for q in (re.escape(sys.argv[1])+'"', '[^"]*'+re.escape(sys.argv[1])):          # the whole text first, then a part of it
    for n in re.findall(r'<node[^>]*>',t):
        if re.search(r'(text|content-desc)="'+q,n,re.I):
            a=list(map(int,re.findall(r'\d+',re.search(r'bounds="([^"]*)"',n).group(1)))); print((a[0]+a[2])//2,(a[1]+a[3])//2); sys.exit()
PY
}
press(){ XY=$(where "$1"); for j in 1 2 3 4 5 6 7 8; do [ -n "$XY" ] && break; swipe 180 600 180 330 400; sleep 1; XY=$(where "$1"); done; [ -n "$XY" ] || { say "      (no \"$1\" on the screen)"; return 1; }; adb shell input tap $XY; sleep ${2:-1.5}; }
see(){ [ -n "$(where "$1")" ]; ok $? "$2"; }
fresh(){ adb shell am force-stop $P; adb shell am start -W -n $P/.Host > /dev/null; sleep 10; unl; sleep 1; }      # the emulator draws glass very slowly until DottiOS turns it off by itself
crashes(){ adb logcat -d | grep -E -A3 'FATAL EXCEPTION|Fatal signal|JNI DETECTED|ANR in ' | grep -E 'com\.ceonandi|android\.dottios|nandi\.dottios|JNI DETECTED|ANR in com\.ceonandi' >> $O/crashes.txt; adb logcat -d | grep 'DottiOS : call:' >> $O/calls.txt; }
finish(){
  adb logcat -d > $O/logcat-full.txt; grep -E 'DottiOS|dottios|AndroidRuntime|DEBUG   |libc    ' $O/logcat-full.txt | tail -400 > $O/logcat.txt; rm $O/logcat-full.txt
  crashes; [ ! -s $O/crashes.txt ]; ok $? "no crash in the whole run"; cat $O/crashes.txt | head -20
  adb shell pidof $P > /dev/null; ok $? "still running at the end"
  exit $BAD; }
unl(){ for w in "Swipe up to open" "Húzd fel" "hochwischen"; do if [ -n "$(where "$w")" ]; then swipe 180 600 180 250; break; fi; done; }
# the storage is ready some time after the system says it has started
for i in $(seq 1 60); do adb shell "echo a > $S/Download/.t && rm $S/Download/.t" 2>/dev/null && break; sleep 2; done; sleep 15
for i in 1 2 3; do F=0; for d in DCIM Download Pictures Documents Music; do adb push /tmp/ph/$d $S/ > /dev/null || F=1; done; [ $F = 0 ] && break; sleep 10; done; ok $F "sample files copied"
adb logcat -G 16M; adb logcat -c
adb install -r results/DottiOS.apk; ok $? "installs"
adb shell am start -W -n $P/.Host; sleep 6; shot welcome
tap 180 $((H-128)) 2; for i in 1 2 3 4; do tap 180 $((H-52)) 1.5; done; tap 180 $((H-332)) 1.5; tap 180 $((H-44)) 1.5; tap 180 $((H-33)) 1.5; tap 180 $((H-74)) 2; shot why
tap 180 $((H-104)) 4; shot android-page
adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity' | tee $O/top.txt; grep -qi settings $O/top.txt; ok $? "Allow access opens Android's settings page"
adb shell input keyevent 4; sleep 3; shot media-question
adb shell input keyevent 4; sleep 2; adb shell am start -n $P/.Host; sleep 2; open files; shot files-refused; home
adb shell pm grant $P android.permission.READ_MEDIA_IMAGES; adb shell pm grant $P android.permission.READ_MEDIA_VIDEO; sleep 1; adb shell am force-stop $P; sleep 1; adb shell am start -W -n $P/.Host; sleep 6; unl; open files; shot photos-only; home; open pics; sleep 2; shot photos-only-pics; home
adb shell appops set --uid $P MANAGE_EXTERNAL_STORAGE allow; adb shell am force-stop $P; sleep 1; adb shell am start -W -n $P/.Host; sleep 9; unl; shot home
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
top(){ adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity'; }
hastop(){ top | tee -a $O/top.txt | grep -q "$1"; ok $? "$2"; }
back(){ adb shell input keyevent 4; sleep ${1:-1.5}; }
dotti(){ adb shell am start -n $P/.Host > /dev/null; sleep ${1:-3}; }
F=/data/user_de/0/$P/shared_prefs/alarms.xml
ring(){ # seconds from now, what
  adb shell am force-stop com.android.chrome; NOW=$(adb shell date +%s | tr -d '\r'); T=$(( (NOW+$1)*1000 ))
  printf "<?xml version='1.0' encoding='utf-8' standalone='yes' ?>\n<map><string name=\"list\">Z&#9;0&#9;$T&#9;0&#9;$2&#10;</string><int name=\"lang\" value=\"${LG:-0}\" /></map>\n" > /tmp/alarms.xml
  adb shell am kill $P; adb shell "kill -9 \$(pidof $P)" 2>/dev/null; sleep 1; adb push /tmp/alarms.xml $F > /dev/null; adb shell "chown \$(stat -c %u:%g /data/user_de/0/$P) $F; chmod 660 $F; restorecon $F"
  adb shell "am broadcast -a plan -n '$P/.Ring\$Wake'" >> $O/alarm-list.txt; sleep 2; adb shell "kill -9 \$(pidof $P)" 2>/dev/null; adb shell dumpsys alarm | grep -A3 "$P" | head -8 >> $O/alarm-list.txt; }
rang(){ adb shell dumpsys activity services $P | grep -q 'ServiceRecord.*Ring'; ok $? "$1"; }
hush(){ adb shell dumpsys activity services $P | head -30 >> $O/services.txt; adb shell am start-foreground-service -n $P/.Ring -a stop > /dev/null 2>&1; adb shell "am startservice -n $P/.Ring -a stop" > /dev/null 2>&1; sleep 2; }
# the sliders and switches of the control centre
switches(){
vol(){ adb shell dumpsys audio | grep -A12 'STREAM_MUSIC:' | grep -m1 -oE 'streamVolume:[0-9]+|Current: .*' ; }; lit(){ adb shell settings get system screen_brightness | tr -d '\r'; }
cc(){ swipe 330 6 330 500; sleep 1.5; }
V0=$(vol); cc; swipe 303 395 303 285 500; sleep 1; V1=$(vol); shot control-centre-volume; say "      volume: $V0 -> $V1"; [ "$V0" != "$V1" ]; ok $? "the volume slider changes the phone's volume"
swipe 221 285 221 385 500; sleep 1; shot control-centre-brightness; adb shell dumpsys window windows | grep -q 'sbrt='; ok $? "without a permission the brightness slider works in DottiOS"; home
open settings; press "Display" 2; press "Brightness in every app" 3; hastop com.android.settings "and Android's page for the permission opens"; dotti; home
adb shell appops set $P WRITE_SETTINGS allow; adb shell settings put system screen_brightness 200; fresh; L0=$(lit); cc; swipe 221 285 221 385 500; sleep 1; L1=$(lit); say "      brightness: $L0 -> $L1"; [ "$L1" -lt "$L0" ]; ok $? "with the permission it sets the phone's brightness"; home; adb shell settings put system screen_brightness 200
# the other switches of every day
zen(){ adb shell settings get global zen_mode | tr -d '\r'; }
adb shell cmd notification allow_dnd $P; cc; press "No disturbance" 2; [ "$(zen)" != 0 ]; ok $? "No disturbance turns Android's own on"; press "No disturbance" 2; [ "$(zen)" = 0 ]; ok $? "and off again"; home
for z in 1 2; do dotti 2; cc; press "Battery saver" 6; top | grep -q com.android.settings && break; adb shell dumpsys activity activities | grep -E 'Resumed|\* Task' | head -12 >> $O/steps.txt; adb logcat -d | grep -i 'ActivityTaskManager\|BatterySaver' | tail -12 | cut -c1-240 >> $O/steps.txt; done; if adb logcat -d | grep -q 'Unable to start activity.*BatterySaverSettings'; then say "      the battery saver tile asks for Android's page, but that page itself crashes in this emulator (a part of Google's is missing)"; else hastop com.android.settings "the battery saver tile opens Android's page for it"; fi; dotti; home
cc; press "Screenshot" 6; shot screenshot-made; adb shell "ls $S/DCIM/Screenshots $S/Pictures/Screenshots 2>/dev/null" | grep DottiOS.png | tee -a $O/steps.txt | grep -q png; ok $? "a screenshot is a real picture on the phone"; home
}
[ "$HALF" = 3 ] && { switches; finish; }                  # HALF=3: only these
if [ ! -f ci/quick ]; then                                # an empty file ci/quick skips the older half while the new tests are being written
# ---------- 0.5: Android apps, web search, alarms, phone apps ----------
swipe 300 400 60 400 150; swipe 300 400 60 400 150; swipe 300 400 60 400 150; swipe 300 400 60 400 150; swipe 300 400 60 400 150; shot library; swipe 180 700 180 200; shot library-your-apps; home
swipe 180 300 180 520 180; adb shell input text "settings"; sleep 1; shot find-android-app; home
open chrome; sleep 6; shot opened-chrome; hastop com.android.chrome "opens an Android app from Find"; dotti
swipe 180 300 180 520 180; adb shell input text "teal%sfrogs"; sleep 1; adb shell input keyevent 66; sleep 10; shot web-search; hastop com.android.chrome "a web search opens in the default browser"; dotti
# alarms. The list is written the way DottiOS writes it, then Android has to do the rest
adb root > /dev/null; sleep 4; adb wait-for-device
open dotticlock; tap 64 729; shot alarm-tab; tap 310 640 1.5; shot alarm-new; sleep 2; adb shell cat $F > $O/alarms-from-dottios.txt; grep -q 'A&#9;\|A	' $O/alarms-from-dottios.txt; ok $? "an alarm made in DottiClock reaches Android"; home
adb shell pm grant $P android.permission.POST_NOTIFICATIONS
ring 25 Closed; adb shell input keyevent 3; adb shell pidof $P > /dev/null; [ $? != 0 ]; ok $? "DottiOS is really closed before the alarm"; sleep 28; shot alarm-closed; rang "alarm rings while DottiOS is closed"; hush
ring 25 Screen; adb shell input keyevent 223; sleep 28; shot alarm-screen-off; rang "alarm rings with the screen off"; adb shell dumpsys power | grep -q 'mWakefulness=Awake'; ok $? "and turns the screen on"; hastop AlarmScreen "and shows the alarm screen"; hush; adb shell input keyevent 224; adb shell wm dismiss-keyguard; sleep 1
adb shell dumpsys battery unplug; adb shell settings put global low_power 1; adb shell dumpsys deviceidle force-idle > /dev/null; ring 25 Saver; adb shell input keyevent 223; sleep 30; rang "alarm rings with battery saver and deep sleep on"; hush; adb shell dumpsys deviceidle unforce > /dev/null; adb shell settings put global low_power 0; adb shell dumpsys battery reset; adb shell input keyevent 224; adb shell wm dismiss-keyguard
crashes; ring 150 Restart; adb reboot; sleep 25; adb wait-for-device; for i in $(seq 1 60); do [ "$(adb shell getprop sys.boot_completed | tr -d '\r')" = 1 ] && break; sleep 2; done; N2=$(adb shell date +%s | tr -d '\r'); L=$(( T/1000-N2 )); say "restarted, $L seconds before the alarm"; [ $L -gt 0 ] && sleep $((L+6)); shot alarm-after-restart; rang "alarm rings after a restart, before DottiOS was opened"; adb root > /dev/null; sleep 3; adb wait-for-device; hush
adb shell input keyevent 82; adb shell wm dismiss-keyguard; adb shell svc power stayon true; adb shell settings put system screen_off_timeout 1800000; sleep 2; dotti 8; unl; shot after-restart; adb shell appops set --uid $P MANAGE_EXTERNAL_STORAGE allow
# notifications of all apps
adb shell cmd notification allow_listener $P/$P.Notes; adb shell su 2000 cmd notification post -S messaging --conversation Anna --message "Anna:See you at six" t1 hello >> $O/steps.txt 2>&1; adb shell su 2000 cmd notification post -t "Parcel" t2 "Arrives tomorrow" >> $O/steps.txt 2>&1; sleep 5; adb shell dumpsys notification --noredact | grep -E "NotificationRecord|listeners|Notes" | head -20 > $O/notifications.txt; swipe 120 6 120 560; sleep 2; shot notifications; see "Parcel" "the notification centre shows notifications of other apps"; home; swipe 330 6 330 500; sleep 1; shot control-centre; see "Wi-Fi" "the control centre opens at the right corner"; press "Edit" 1; shot control-centre-edit; tap 304 61 1; home
switches
# contacts, messages, calls, calendar
for p in READ_CONTACTS WRITE_CONTACTS READ_SMS SEND_SMS CALL_PHONE READ_CALL_LOG READ_CALENDAR CAMERA RECORD_AUDIO; do adb shell pm grant $P android.permission.$p || say "FAIL  could not allow $p"; done
R=$(adb shell content insert --uri content://com.android.contacts/raw_contacts --bind account_type:n: --bind account_name:n: 2>/dev/null); ID=$(adb shell content query --uri content://com.android.contacts/raw_contacts --projection _id | tail -1 | sed 's/.*_id=//' | tr -d '\r')
adb shell "content insert --uri content://com.android.contacts/data --bind raw_contact_id:i:$ID --bind mimetype:s:vnd.android.cursor.item/name --bind data1:s:'Anna Teal'"; adb shell "content insert --uri content://com.android.contacts/data --bind raw_contact_id:i:$ID --bind mimetype:s:vnd.android.cursor.item/phone_v2 --bind data1:s:'+3630555001'"
adb emu sms send +3630555001 "Shall we meet at six?" > /dev/null; sleep 4; adb shell am force-stop $P; dotti 7; swipe 180 600 180 250
open dotticontacts; sleep 1; shot contacts; tap 150 274 2; shot contact; back; home
open dottimessages; sleep 1; shot messages; tap 180 214 2; shot message; tap 120 $((H-40)) 1; adb shell input text "Yes"; sleep 1; shot message-typing; tap 318 $((H-294-40)) 4; shot message-sent; adb shell content query --uri content://sms/sent --projection body | tee $O/sent.txt | grep -q Yes; ok $? "a text message is sent and stored"; back; home
open dottiphone; sleep 1; for k in "82 200" "180 200" "278 200" "82 275"; do tap $k 0.3; done; shot phone; home
open dottiphone; sleep 1; for d in 1 2 3 4 5 6 7; do tap 82 200 0.2; done; tap 180 502 5; shot calling; adb shell dumpsys telecom | grep -iE 'state|Call ' | head -20 > $O/telecom.txt; adb shell dumpsys telecom | grep -qE 'DIALING|ACTIVE|CONNECTING'; ok $? "places a call"; adb shell input keyevent KEYCODE_ENDCALL; sleep 2; adb shell input keyevent 224; adb shell wm dismiss-keyguard; sleep 1; dotti; home
open dotticalendar; sleep 1; shot calendar; home
# camera
open dotticamera; sleep 6; shot camera; C0=$(adb shell ls $S/DCIM/Camera | grep -c IMG_); tap 180 $((H-104)) 6; shot camera-after; C1=$(adb shell ls $S/DCIM/Camera | grep -c IMG_); [ "$C1" -gt "$C0" ]; ok $? "takes a photo"; tap 180 $((H-189)) 3; tap 180 $((H-104)) 5; shot filming; tap 180 $((H-104)) 4; adb shell ls -l $S/DCIM/Camera | tee $O/camera.txt | grep -q VID_; ok $? "films a video"; home
# sharing into DottiOS
adb shell am start -a android.intent.action.SEND -t text/plain --es android.intent.extra.TEXT "Shared-words" -n $P/.Receive > /dev/null; sleep 4; shot shared; home
# this phone, updates, keyboard, store, weather
open settings; press "This phone" 2; shot this-phone; swipe 180 700 180 250; shot this-phone2; home
open dottistore; sleep 1; shot store; tap 180 144 1; adb shell input text "calculator"; sleep 1; adb shell input keyevent 66; sleep 1; tap 97 208 8; shot store-found; tap 180 320 5; shot store-app; home
open weather; tap 180 200 1; adb shell input text "Budapest"; sleep 1; adb shell input keyevent 66; sleep 8; shot weather; home
open music; tap 180 200 4; adb shell input keyevent 3; sleep 4; adb shell dumpsys media_session | grep -A12 $P | grep -q 'state=PLAYING\|state=3\|PlaybackState {state=3'; ok $? "music goes on in the background"; adb shell cmd statusbar expand-notifications; sleep 2; shot music-controls; adb shell cmd statusbar collapse; dotti; open music; tap 180 640 1; home
adb unroot > /dev/null; sleep 4; adb wait-for-device; adb logcat -d | grep -c 'Fatal signal'; home
# data has to survive an update
fresh; open notes; tap 300 $((H-86)) 2; adb shell input text "Survives"; sleep 2; home; sleep 2
adb shell input keyevent 3; sleep 2; adb install -r results/DottiOS.apk > /dev/null; ok $? "installs over the old version"; adb shell am start -W -n $P/.Host; sleep 7; unl; open notes; shot notes-after-update; see "Survives" "a new note is still there after the update"; home
adb shell dumpsys meminfo $P | grep -E 'TOTAL|Native Heap' | head -3 | tee -a $O/checks.txt
adb shell dumpsys role 2>/dev/null | grep -A2 HOME | head -4 >> $O/checks.txt
adb shell cmd role add-role-holder --user 0 android.app.role.HOME $P 0; sleep 2; adb shell input keyevent 3; sleep 3; shot as-home-screen; open files; shot home-screen-still-works; home; adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity' | grep -q $P; ok $? "works as the home screen"
adb shell cmd role add-role-holder --user 0 android.app.role.HOME com.google.android.apps.nexuslauncher 0; sleep 2; adb shell input keyevent 3; sleep 3; shot android-home-again; adb shell am start -n $P/.Host; sleep 3; open calc; shot back-again; home; open music; sleep 1; shot music-still-there
fi
# ---------- 0.6: the graphics chip, docks, fingerprint, emoji, and coming from 0.5 ----------
pin(){ for d in "$@"; do case $d in 1) tap 92 $PY .4;; 2) tap 180 $PY .4;; 3) tap 268 $PY .4;; 4) tap 92 $((PY+78)) .4;; esac; done; sleep 1.5; }
PY=$(( (H-530)/2+44+58+34+38 ))
lockit(){ adb shell am force-stop $P; adb shell am start -W -n $P/.Host > /dev/null; sleep ${1:-10}; }           # it always starts locked
unpin(){ lockit; swipe 180 700 180 200; pin 1 2 3 4; sleep 1; }
sett(){ fresh; open settings; }
if [ ! -f ci/quick ]; then
adb logcat -d | grep 'glass:' | tee -a $O/checks.txt
fresh; shot glass-home; see "DottiNotes" "the screen can be read"
# the phone's own fingerprint reader: a finger is saved in Android first
adb shell locksettings set-pin 1111 >> $O/steps.txt; adb shell am start -a android.settings.FINGERPRINT_ENROLL > /dev/null; sleep 5; adb shell input text 1111; adb shell input keyevent 66; sleep 4; shot finger-enroll
for w in "I agree" "More" "I agree" "Start" "Next" "Continue"; do XY=$(where "$w"); [ -n "$XY" ] && { adb shell input tap $XY; sleep 2; }; done
for i in $(seq 1 14); do "$ADB" emu finger touch 1 < /dev/null > /dev/null 2>&1; sleep .5; "$ADB" emu finger remove 1 < /dev/null > /dev/null 2>&1; sleep .5; done; shot finger-saved; press Done 2
FP=$(adb shell dumpsys fingerprint | grep -o '"count":[0-9]*' | head -1); say "      saved fingers: $FP"
fresh; open settings; press "Lock screen" 2; press "PIN" 2; shot pin-new
pin 1 2 3 4; pin 1 2 3 4; shot pin-set; home; shot pin-home
finger(){ "$ADB" emu finger touch $1 < /dev/null > /dev/null 2>&1; sleep .6; "$ADB" emu finger remove $1 < /dev/null > /dev/null 2>&1; sleep 1.5; }
opened(){ see "DottiNotes" "$1"; } ; shut(){ [ -z "$(where "DottiNotes")" ]; ok $? "$1"; }
lockit; shot locked; shut "starts locked"; swipe 180 700 180 200; see "Emergency call" "the emergency call button is on the PIN page"; shot pin-asked; pin 4 3 2 1; shut "a wrong PIN does not open"; pin 1 2 3 4; shot pin-opened; opened "the PIN opens"
lockit; see "Touch the fingerprint" "the lock screen listens to the reader without a button"; shot finger-waiting; finger 9; shot finger-wrong; shut "a wrong finger does not open"; finger 1; shot finger-opened; opened "the right finger opens"
lockit; for i in 1 2 3 4 5; do finger 9; done; shot finger-five; finger 1; shut "after five wrong fingers the right one is not enough"; swipe 180 700 180 200; pin 1 2 3 4; opened "but the PIN is"
# another app hands something over while DottiOS is locked
lockit; adb shell am start -a android.intent.action.SEND -t text/plain --es android.intent.extra.TEXT "Behind-the-PIN" -n $P/.Receive > /dev/null; sleep 5; shot shared-while-locked; [ -z "$(where "Behind-the-PIN")" ]; ok $? "a shared text does not get around the PIN"; pin 1 2 3 4; shot shared-after-pin; see "Behind-the-PIN" "and it is there after the PIN"; home
adb logcat -d | grep -i 'fingerprint' | tail -20 >> $O/steps.txt; adb logcat -d | grep -c 'FATAL EXCEPTION'
sleep 32; unpin; open settings; press "Home screen" 2; press "Floating" 1; shot dock-settings; adb shell am force-stop $P; unpin; shot dock-floating; see "DottiClock" "the floating dock shows its apps"
open settings; press "Home screen" 2; press "Off" 1; unpin; shot dock-off; see "DottiClock" "without a dock the apps are on the page"; see "DottiNotes" "all of them"
open settings; press "Home screen" 2; press "2 rows" 1; unpin; shot dock-two-rows; see "DottiClock" "and they come back with the dock"
open notes; tap 300 $((H-86)) 2; tap 28 $((H-272)) 1.5; tap 83 $((H-272)) 1; shot emoji-page; tap 30 $((H-225)) 1; shot emoji-typed
adb shell locksettings clear --old 1111 >> $O/steps.txt
fi
[ "$HALF" = 1 ] && finish
# ---------- 0.7 ----------
[ -f ci/quick ] && { adb root > /dev/null; sleep 3; adb wait-for-device; adb shell cmd role add-role-holder --user 0 android.app.role.HOME $P 0; adb shell cmd role add-role-holder --user 0 android.app.role.HOME com.google.android.apps.nexuslauncher 0; for p in READ_CONTACTS READ_PHONE_STATE CALL_PHONE POST_NOTIFICATIONS; do adb shell pm grant $P android.permission.$p; done; sett; press "Lock screen" 2; press "Off. Tap to set" 2; pin 1 2 3 4; pin 1 2 3 4; home; open notes; tap 300 $((H-86)) 2; adb shell input text "Survives"; sleep 2; home; }
F=/data/user_de/0/$P/shared_prefs/alarms.xml
adb shell am force-stop $P; adb shell am start -W -n $P/.Host > /dev/null; sleep 6; unpin
press_hold(){ adb shell input swipe $(($1*K)) $(($2*K)) $(($1*K)) $(($2*K)) 900; sleep 1.5; }
press_hold 180 690; shot home-edit; tap 306 27 2; shot home-edited; see "Search" "the home screen can be edited and left again"      # it moves all the time, so the page cannot be read while editing
# the same PIN page as before, then the PIN is taken off so that the rest is quick
open settings; press "Lock screen" 2; press "On. Tap to change" 2; pin 1 2 3 4; press "Remove PIN" 1; shot pin-removed; home
# a backup: no PIN in it, the phone's own choices are in it, and it can be put back
sett; press "This phone" 2; press "Backups" 2; press "Back up now" 5; shot backup; B=$(adb shell ls $S/DottiOS/Backups | grep zip | tail -1 | tr -d '\r'); adb pull "$S/DottiOS/Backups/$B" /tmp/b.zip > /dev/null; python3 -c "import zipfile; z=zipfile.ZipFile('/tmp/b.zip'); n=z.namelist(); print(n); assert 'phone.txt' in n and 'slot0.dat' in n and z.testzip() is None"; ok $? "a backup is a whole file with the phone's choices in it"
home; open notes; tap 300 $((H-86)) 2; adb shell input text "Afterbackup"; sleep 2; home; sleep 2; sett; press "This phone" 2; press "Backups" 2; press "$(echo $B | cut -c9-18)" 2; press "Replace and restart" 9; unl; open notes; shot backup-restored; see "Survives" "notes from the backup are back"; [ -z "$(where Afterbackup)" ]; ok $? "and what was written later is gone"; home
printf 'broken' > /tmp/bad.zip; adb push /tmp/bad.zip $S/DottiOS/Backups/DottiOS-2026-01-01-0000.zip > /dev/null; sett; press "This phone" 2; press "Backups" 2; press "2026-01-01" 2; press "Replace and restart" 4; shot backup-broken; home; open notes; see "Survives" "a broken backup changes nothing"; home; adb shell rm $S/DottiOS/Backups/DottiOS-2026-01-01-0000.zip
# the screen off and on: one lock screen, DottiOS's own
adb shell input keyevent 223; sleep 2; adb shell input keyevent 224; sleep 3; shot woken; see "Swipe up to open" "after the screen was off there is one lock screen"; unl; see "DottiNotes" "and one swipe opens it"
# calls, with DottiOS as the phone app for the moment
OLD=$(adb shell cmd role get-role-holders android.app.role.DIALER | tr -d '\r'); adb shell cmd role add-role-holder --user 0 android.app.role.DIALER $P 0; sleep 2
"$ADB" emu gsm call 5551234 < /dev/null > /dev/null; sleep 5; shot call-incoming; see "Decline" "an incoming call can be declined"; press "Answer" 4; shot call-active; adb shell dumpsys telecom | grep -q ACTIVE; ok $? "and answered"
ear(){ adb shell dumpsys power | grep 'DottiOS:ear' | tee -a $O/steps.txt | grep -q PROXIMITY; }
adb shell dumpsys telecom | grep -i 'audio\|route' | head -20 >> $O/steps.txt; ear || press "Speaker" 3; shot call-ear; adb logcat -d | grep "call: state" | tail -6 | tee -a $O/checks.txt; if adb logcat -d | grep -q "route 8 of 8\|sensor false"; then say "      this emulator only has a speaker for calls, so the proximity sensor cannot be tried here"; else ear; ok $? "the proximity sensor turns the screen off at the ear"; press "Speaker" 3; ear; [ $? != 0 ]; ok $? "but not with the speaker on"; fi
press "Keypad" 1; shot call-keys; press "Keypad" 1
live(){ adb shell dumpsys telecom | grep -qE 'state=(ACTIVE|ON_HOLD|HOLDING|RINGING|DIALING)|\[(ACTIVE|ON_HOLD|RINGING)'; }
calls(){ adb logcat -d | grep 'DottiOS : call:' | tail -${1:-8} | tee -a $O/checks.txt; }
dotti 3; shot call-pill; tap 50 19 3; see "End call" "the green pill in DottiOS leads back to the call"
press "End call" 4; shot call-ended; live; [ $? != 0 ]; ok $? "and it can be ended"; calls; [ -z "$(where "End call")" ]; ok $? "then the call page is gone"
dotti 3; "$ADB" emu gsm call 5551234 < /dev/null > /dev/null; sleep 5; press "Answer" 4
if [ -n "$(where Hold)" ]; then press "Hold" 4; shot call-held; adb shell dumpsys telecom > $O/telecom-hold.txt; calls
  if [ -n "$(where "Go on")" ]; then ok 0 "a call can be held"; press "Go on" 3; see "Hold" "and taken up again"
  elif adb logcat -d | grep 'DottiOS : call: removed' | tail -1 | grep -qE 'cause (1|3|4|9)'; then say "      the network of this emulator ends a call that is put on hold, so that could not be tried here"
  else ok 1 "a call can be held"; fi
else say "      this network cannot hold calls, so there is no Hold button"; fi
bye(){ "$ADB" emu gsm cancel 5551234 < /dev/null > /dev/null; sleep 3; adb shell input keyevent 224; sleep 1; adb shell wm dismiss-keyguard; }
bye; dotti; home
# the same in Hungarian and German, and the alarm
for L in "Magyar|hu|Fogad" "Deutsch|de|Annehmen"; do adb shell input keyevent 224; sett; press "$( [ "${L#Deutsch}" != "$L" ] && echo Nyelv || echo Language )" 2; press "${L%%|*}" 2; home; sleep 2; C=${L#*|}; C=${C%%|*}; "$ADB" emu gsm call 5551234 < /dev/null > /dev/null; sleep 5; shot call-$C; see "${L##*|}" "the call screen speaks $C"; "$ADB" emu gsm cancel 5551234 < /dev/null > /dev/null; sleep 3; adb root > /dev/null; sleep 3; adb wait-for-device; adb shell wm dismiss-keyguard; LG=$([ $C = hu ] && echo 1 || echo 2); ring 20 ""; adb shell input keyevent 223; sleep 24; shot alarm-$C; see "$([ $C = hu ] && echo Szundi || echo schlummern)" "the alarm speaks $C"; hush; adb unroot > /dev/null; sleep 3; adb wait-for-device; adb shell input keyevent 224; dotti 6; unl; done
sett; press "Sprache" 2; press "English" 2; home
[ -n "$OLD" ] && adb shell cmd role add-role-holder --user 0 android.app.role.DIALER $OLD 0
# the look: light, dark and frosted glass
for p in "Wallpaper and colours" "Icons" "Liquid Glass" "Display" "Notifications" "Control centre"; do sett; press "$p" 2; shot "page-$(echo $p | tr 'A-Z ' 'a-z-')"; home; done
# somebody who comes from 0.6
if [ -f /tmp/old.apk ]; then
  adb uninstall $P > /dev/null; adb install /tmp/old.apk > /dev/null; ok $? "0.6 installed again"; adb shell am start -W -n $P/.Host; sleep 7; tap 180 $((H-128)) 2; for i in 1 2 3 4; do tap 180 $((H-52)) 1.5; done; tap 180 $((H-332)) 1.5; tap 180 $((H-44)) 1.5; tap 180 $((H-33)) 1.5; tap 180 $((H-74)) 2; tap 180 $((H-104)) 4; adb shell input keyevent 4; sleep 2; adb shell input keyevent 4; sleep 2; dotti; fresh; shot old-start
  find1 notes; shot old-notes; tap 300 $((H-86)) 2; adb shell input text "Zebra%skeeps%sthis"; sleep 2; shot old-note; home; sleep 2; shot old-0.6; sleep 2; adb shell input keyevent 3; sleep 3
  adb install -r results/DottiOS.apk > /dev/null; ok $? "0.7 installs over 0.6"; adb shell am start -W -n $P/.Host; sleep 8; fresh; shot new-0.7; open notes; shot new-0.7-notes; see "Zebra keeps this" "a note from 0.6 is still there"; fresh; shot new-0.7-navigation
fi
finish
