#!/bin/sh
# Builds the bootable disk image (build/dottios.img)
set -e
gcc -m32 -march=pentium4 -mfpmath=sse -Os -ffast-math -ffreestanding -fno-builtin -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fno-tree-loop-distribute-patterns -mstackrealign -w -c src/kernel.c -o build/kernel.o
ld -m elf_i386 -T src/kernel.ld -o build/kernel.elf build/kernel.o
objcopy -O binary -j .text build/kernel.elf build/kernel.bin
python3 - <<'P'
import os,subprocess
k=open('build/kernel.bin','rb').read(); n=(len(k)+511)//512
assert n<=1100 and 0x10000+n*512<0x9f000-16384,'kernel too big'
subprocess.check_call(['nasm','-f','bin','-DKSECT=%d'%n,'-o','build/boot.bin','src/boot.asm'])
b=open('build/boot.bin','rb').read(); assert len(b)==4096
img=bytearray(8*1024*1024); img[0:4096]=b; img[4096:4096+len(k)]=k; img[2047*512:2047*512+4]=b'DOTI'
img[446:462]=bytes([0x80,0,2,0,0x7f,0x0f,0x3f,0])+ (1).to_bytes(4,'little')+(len(img)//512-1).to_bytes(4,'little')
open('build/dottios.img','wb').write(img); print('kernel',len(k),'bytes,',n,'sectors; image',len(img))
P
size build/kernel.elf
