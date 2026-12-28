#!/bin/sh
# autopilot through a whole tour: tests/tour.sh <route bits> "<shot frames>"
export PATH=/opt/bin:$PATH GDK=${GDK:-/opt/sgdk}
make clean >/dev/null; make EXTRA_FLAGS="-DAUTOSTAGE=$1 -DAUTOTOUR" 2>&1 | grep rror; cp out/rom.bin gen/at$1.bin
ROM=gen/at$1.bin sh tests/run.sh f$1 9500 "$2,ram@440,ram@2100,ram@2600,ram@4200,ram@4900,ram@6400,ram@7100,ram@8900">/dev/null; python3 tests/ram.py missed,vbn,rpos,disp,side:1,leg:1,stage:1 shots/f$1_*.ram
