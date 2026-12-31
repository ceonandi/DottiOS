#!/system/bin/sh
# Runs after every start. The first time, DottiOS becomes the home screen. After that the choice in Settings counts.
P=com.ceonandi.dottios
[ "$(settings get global dottios_home)" = 1 ] && exit 0
for i in $(seq 1 60); do
  pm path $P > /dev/null 2>&1 && cmd role add-role-holder --user 0 android.app.role.HOME $P 0 && settings put global dottios_home 1 && am start -a android.intent.action.MAIN -c android.intent.category.HOME && exit 0
  sleep 2
done
