#!/bin/sh
set -e
mkdir -p gen shots
g++ -O2 -w -ffast-math tools/bake.cpp -o bake && TK=1 TM=1 T2=1 ./bake
gcc -O2 -w -Isrc/core src/core/*.c gen/data.c tests/host.c tests/raster_ref.c -o host && ./host
