#!/bin/bash
set -e
gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-stack-protector -O2 -c user/user.c -o user/user.o
gcc -m32 -ffreestanding -nostdlib -fno-pic -fno-stack-protector -O2 -c user/libdhara.c -o user/libdhara.o
ld -m elf_i386 -T user/link.ld user/user.o user/libdhara.o -o user/user.elf
dd if=user/user.elf of=disk.img bs=512 seek=100000 conv=notrunc status=none

nasm -f elf32 boot/boot.asm -o boot.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/kernel.c -o kernel.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/net.c -o net.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/cpu.c -o cpu.o
nasm -f elf32 src/interrupts.asm -o interrupts.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/memory.c -o memory.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/disk.c -o disk.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/fs.c -o fs.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/libc.c -o libc.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/process.c -o process.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/scheduler.c -o scheduler.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/syscall.c -o syscall.o
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -c src/security.c -o security.o
for f in wall font widths digits logo icons; do
  (cd assets && objcopy -I binary -O elf32-i386 -B i386 $f.raw ../$f.o)
done
ld -m elf_i386 -T boot/linker.ld -o dharaos.bin boot.o kernel.o net.o cpu.o interrupts.o memory.o disk.o fs.o libc.o process.o scheduler.o syscall.o security.o wall.o font.o widths.o digits.o logo.o icons.o
cp dharaos.bin isodir/boot/
grub-mkrescue -o dharaos.iso isodir 2>/dev/null
echo "build ok: dharaos.iso"
