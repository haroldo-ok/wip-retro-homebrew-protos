#!/bin/sh
# autopilot run of every course: missed frames and a contact sheet each
export PATH=/opt/bin:$PATH GDK=${GDK:-/opt/sgdk}
for s in ${*:-0 1 2 3 4 5 6 7}; do make clean >/dev/null; make EXTRA_FLAGS="-DAUTOSTAGE=$s" 2>&1 | grep -E "rror"; cp out/rom.bin gen/auto$s.bin; ROM=gen/auto$s.bin sh tests/run.sh s$s 2300 "ram@300,ram@2290,shot@120,shot@420,shot@600,shot@800,shot@1000,shot@1200,shot@1350,shot@1450,shot@1550,shot@1650,shot@1750,shot@1900" >/dev/null; python3 tests/ram.py missed,vbn,rpos,hits shots/s${s}_*.ram; done
