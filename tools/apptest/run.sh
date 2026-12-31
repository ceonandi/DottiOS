#!/bin/sh
# builds the app's native half for this computer and runs it against a made-up phone folder
set -e
J=$(dirname $(dirname $(readlink -f $(which javac))))/include; mkdir -p build/apptest shots; I="-Itools/apptest/stub -I$J -I$J/linux"
clang -fPIC -std=gnu11 -O2 -ffast-math -ffreestanding -fno-builtin -w -Isrc -isystem src/stb/inc -c src/android.c -o build/apptest/a.o
clang -fPIC -std=gnu11 -O1 -g -Wall -Wno-unused-parameter $I -c src/host.c -o build/apptest/h.o; clang -fPIC -w $I -c tools/apptest/stub/test.c -o build/apptest/t.o
[ -f build/apptest/libnetsurf.a ] || { cmake -S netsurf -B build/apptest/ns -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release >/dev/null && cmake --build build/apptest/ns -j16 2>&1 | grep -E 'error|Error' || true; cp build/apptest/ns/libnetsurf.a build/apptest/; }
clang -shared -o build/apptest/libdottios.so build/apptest/?.o -Wl,--whole-archive build/apptest/libnetsurf.a -Wl,--no-whole-archive -Wl,-Bsymbolic -lpthread -lz -lm; javac -d build/apptest tools/apptest/com/ceonandi/dottios/Core.java 2>/dev/null
rm -rf /tmp/ph /tmp/pd; mkdir -p /tmp/pd/ns; cp netsurf/assets/ns/* /tmp/pd/ns/; python3 tools/apptest/phone.py /tmp/ph
java -Xcheck:jni -cp build/apptest com.ceonandi.dottios.Core /tmp/ph /tmp/pd
[ -z "$1" ] || java -Xcheck:jni -cp build/apptest com.ceonandi.dottios.Core /tmp/ph /tmp/pd "$1"
