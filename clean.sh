#!/bin/bash
cd "$(dirname "$0")"

echo "Cleaning temporary build files..."

rm -f build/*.o
rm -f build/kernel.elf
rm -f build/*-test.iso
rm -f iso/boot/kernel.elf

echo "Cleanup complete!"
