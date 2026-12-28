#!/bin/bash
set -e

cd "$(dirname "$0")"

echo "=== Building VOID-OS v0.5.2 ==="

mkdir -p build

echo "[1/5] Assembling bootloader..."
nasm -f elf32 boot/boot.asm -o build/boot.o

echo "[2/5] Compiling kernel..."
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector \
    -fno-builtin -O2 -Wall -Wextra \
    -c kernel/kernel.c -o build/kernel.o

echo "[3/5] Linking kernel..."
ld -m elf_i386 -T linker.ld \
    -o build/kernel.elf build/boot.o build/kernel.o

echo "[4/5] Checking Multiboot compatibility..."
grub-file --is-x86-multiboot build/kernel.elf
echo "Multiboot check passed!"

echo "[5/5] Creating test ISO..."
cp build/kernel.elf iso/boot/kernel.elf
grub-mkrescue -o build/VOID-OS-v0.5.2-test.iso iso

echo
echo "=== BUILD SUCCESSFUL ==="
echo "ISO: build/VOID-OS-v0.5.2-test.iso"
