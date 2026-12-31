# Meridian Drift (Sega Master System)
Build: install SDCC 4.2 and devkitSMS in ~/.devkitsms, `touch ~/.devkitsms/lib/crt0_sms.lst`, then
`python3 gen.py && python3 music.py && make`. (gen.py needs numpy, scipy, pillow.)

- src/engine.s  Z80 polygon engine, stars, sprites, display-list flush, render coroutine
- src/main.c    game; src/ui.c docked and pause screens (ROM bank 12)
- gen.py        ships, planets, tiles, lookup tables; music.py  tunes and effects
- web/          WebAssembly player (z80.c is by superzazu, MIT, see LICENSE.z80)
