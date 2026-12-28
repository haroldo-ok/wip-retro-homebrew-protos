#!/bin/sh
# play.sh ROM ELF SCRIPT OUTDIR : runs a scripted session in PicoDrive (CORE=picodrive_libretro.so)
cd "$(dirname "$0")/.."
[ -x tests/harness ] || gcc -O2 -o tests/harness tests/harness.c -ldl
mkdir -p "$4"
TELE=$(${GENDEV:-/opt/toolchains/sega}/sh-elf/bin/sh-elf-nm "$2" | awk '$3=="_tele"{print $1}') tests/harness "${CORE:-/home/claude/tc/picodrive/picodrive_libretro.so}" "$1" "$3" "$4"
