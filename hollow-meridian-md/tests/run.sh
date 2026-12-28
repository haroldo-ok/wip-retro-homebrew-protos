#!/bin/bash
# tests/run.sh genesis_plus_gx_libretro.so   (needs libretro.h: set LIBRETRO_INC)
set -e; cd "$(dirname "$0")/.."; T=tests/.tmp; mkdir -p $T
cc -O2 -o $T/harness tests/libretro_harness.c -I"${LIBRETRO_INC:?set LIBRETRO_INC}" -ldl -lm
rm -f out/release/src/*.o; make >/dev/null; cp out/rom.bin $T/game.bin; cp out/release/symbol.txt $T/game.txt
$T/harness "$1" $T/game.bin 1300 "300-303:start,560-700:up,640-760:b,700-760:right,780-783:c,800-803:start,ram@540,ram@790,ram@855,860-863:start,ram@1200,shot@200,shot@700,shot@1200" $T/pad >/dev/null
python3 tests/progress.py $T/game.txt $T/pad pad
rm -f out/release/src/*.o; make EXTRA_FLAGS=-DAUTOPLAY >/dev/null; cp out/rom.bin $T/auto.bin; cp out/release/symbol.txt $T/auto.txt
$T/harness "$1" $T/auto.bin 19000 "$(for f in $(seq 600 600 18600); do printf 'ram@%s,' $f; done)" $T/auto >/dev/null
python3 tests/progress.py $T/auto.txt $T/auto auto
rm -f out/release/src/*.o; make >/dev/null      # leave the normal game in out/
