#!/bin/bash
cd "$(dirname "$0")"

ISO="build/VOID-OS-v0.5.2-test.iso"

if [ ! -f "$ISO" ]; then
    echo "ERROR: ISO not found. Run ./build.sh first."
    exit 1
fi

qemu-system-i386 -cdrom "$ISO" -m 128M -boot d
