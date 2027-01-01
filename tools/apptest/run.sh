#!/bin/sh
# builds the app's native half for this computer and runs it against a made-up phone folder
GL=1; export EMO=${EMO:-/tmp/emp2} EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1
set -e
J=$(dirname $(dirname $(readlink -f $(which javac))))/include; mkdir -p build/apptest shots; I="-Itools/apptest/stub -I$J -I$J/linux"
clang -fPIC -std=gnu11 -O2 -ffast-math -ffreestanding -fno-builtin -w -Isrc -isystem src/stb/inc -DDTEST -c src/android.c -o build/apptest/a.o
clang -fPIC -std=gnu11 -O1 -g -Wall -Wno-unused-parameter $I ${GL:+-D_GNU_SOURCE -include stdint.h -include string.h -include jni.h -include android/native_window_jni.h -include tools/apptest/stub/gtest.h} -c src/host.c -o build/apptest/h.o; clang -fPIC -w $I -c tools/apptest/stub/test.c -o build/apptest/t.o
clang -shared -o build/apptest/libdottios.so build/apptest/?.o -Wl,-Bsymbolic -lpthread -lz -lm -l:libEGL.so.1 -l:libGLESv2.so.2; javac -d build/apptest tools/apptest/com/ceonandi/dottios/Core.java
rm -rf /tmp/ph /tmp/pd; mkdir -p /tmp/pd; python3 tools/apptest/phone.py /tmp/ph
java -Xcheck:jni -cp build/apptest com.ceonandi.dottios.Core /tmp/ph /tmp/pd
[ -z "$1" ] || java -Xcheck:jni -cp build/apptest com.ceonandi.dottios.Core /tmp/ph /tmp/pd "$1"
[ -z "$1" ] && python3 tools/apptest/glass.py
