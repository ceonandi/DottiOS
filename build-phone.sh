#!/bin/sh
# Builds DottiOS as the only program on a Linux phone: build/init-<phone> (64-bit ARM) and build/init-x86 (same code, for tests on a PC)
set -e
D=${1:-samsung-a13}
python3 tools/mklang.py
F="-O3 -ffast-math -ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -fno-pic -fno-pie -static -nostdlib -w -Isrc -isystem src/stb/inc -DDEVICE=\"../devices/$D.h\""
clang --target=aarch64-linux-gnu -mcpu=cortex-a55 -mno-outline-atomics $F -fuse-ld=lld -Wl,-z,max-page-size=4096 -Wl,-s -o build/init-$D src/linux.c
clang --target=x86_64-linux-gnu $F -fuse-ld=lld -Wl,-s -o build/init-x86 src/linux.c
ls -l build/init-$D build/init-x86
