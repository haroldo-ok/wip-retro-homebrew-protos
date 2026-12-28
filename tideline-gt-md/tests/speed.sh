#!/bin/sh
# where the time goes on one course: tests/speed.sh <course>
export PATH=/opt/bin:$PATH GDK=${GDK:-/opt/sgdk}
make clean >/dev/null; make EXTRA_FLAGS="-DAUTOSTAGE=$1" 2>&1 | grep -E "rror"
CORE=/opt/gpgxp/genesis_plus_gx_libretro.so sh tests/run.sh p 1700 "ram@440,ram@1690,shot@500,shot@1000,shot@1500" >/dev/null; python3 tests/ram.py missed,vbn shots/p_*.ram;  python3 tests/prof.py 1000 | head -${2:-16}
