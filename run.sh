#!/bin/bash
pkill -9 qemu-system-i386 2>/dev/null
pkill -9 websockify 2>/dev/null
sleep 1

nasm -f elf32 boot.asm -o boot.o
gcc -m32 -ffreestanding -c kernel.c -o kernel.o
ld -m elf_i386 -T link.ld -o kernel.bin boot.o kernel.o

nohup qemu-system-i386 -kernel kernel.bin -vnc 0.0.0.0:1 > qemu.log 2>&1 &
sleep 2
websockify --web=/usr/share/novnc/ 0.0.0.0:6080 127.0.0.1:5901
