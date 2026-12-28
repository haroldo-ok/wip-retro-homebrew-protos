#!/bin/bash
# main.c -> bank 0 (always mapped), play.c -> bank 1, boss.c -> bank 59, menu.c -> bank 60; data from tools/pack.py
set -e
export PATH="$HOME/.devkitsms/bin:$PATH"; K=$HOME/.devkitsms
cd "$(dirname "$0")"; python3 tools/pack.py > out/pack.log
cd out; rm -f *.rel Brinewing.sms
C="sdcc -c -mz80 -I$K/include --opt-code-speed --max-allocs-per-node ${ALLOCS:-12000}"
$C ../src/main.c -o main.rel & 
$C --codeseg BANK1 --constseg BANK1 ../src/play.c -o play.rel; wait %1
$C --codeseg BANK59 --constseg BANK59 ../src/boss.c -o boss.rel &
$C --codeseg BANK60 --constseg BANK60 ../src/menu.c -o menu.rel; wait
sdcc -o game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 -Wl-b_BANK1=0x14000 -Wl-b_BANK59=0x3B4000 -Wl-b_BANK60=0x3C4000 \
  $K/lib/crt0_sms.rel main.rel play.rel boss.rel menu.rel $K/lib/SMSlib.lib $K/lib/PSGlib.lib
python3 ../tools/link.py
