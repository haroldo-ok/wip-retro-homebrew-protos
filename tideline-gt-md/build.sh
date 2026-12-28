#!/bin/sh
# art + terrain stream + music + code -> out/rom.bin.   needs SGDK 2.12 in $GDK, m68k-elf-gcc on PATH, java, g++, python3 + numpy
# "all" rebuilds everything and wants about 1 GB of free disk for the drawn frames
set -e
cd "$(dirname "$0")"
if [ "$1" = all ]; then mkdir -p gen res/snd
 for p in gen_sprites gen_pics; do g++ -O3 -march=native -ffast-math -w tools/$p.cpp -o gen/$p; gen/$p; done
 python3 tools/dump_course.py; python3 tools/objects.py; python3 tools/tpal.py
 g++ -O3 -march=native -ffast-math -w tools/scene.cpp -o gen/scene
 g++ -O3 -march=native -w tools/stream.cpp -o gen/stream
 g++ -O2 -w tools/bits.cpp -o gen/bits
 for i in 0 1 2 3 4 5 6 7; do gen/scene $i; done
 sh tools/enc.sh nsl=900 th0=140 th1=103 ham=5 minor=9 ghost=40 capt=68 capc=420   # about 4 minutes
 gen/bits
 python3 tools/pack.py; python3 tools/snd.py; fi
make 2>&1 | sed 's/\x1b\[[0-9;]*[mK]//g' | grep -E "error|warning: impl|undefined|Error|overflow" || true
ls -la out/rom.bin
