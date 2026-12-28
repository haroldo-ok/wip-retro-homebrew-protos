# EMBERSHELL 2.1 (Sega Master System)
Original pre-rendered 3D platform game. Hero, worlds, bosses, art and music are all original.

- `embershell.sms`: full game, 9 stages, 4 MB, Sega mapper, battery save
- `embershell-1mb.sms`: 5 stages (world 1 and all three bosses), 1 MB, for flash carts that cannot load 4 MB

Controls: D-pad moves, 1 rolls, 2 jumps (hold for height). Jump during a roll for a spring jump. PAUSE pauses; hold 1 + 2 while paused to return to the map. Hold 1 + 2 for two seconds on the title screen to erase the save.

## Code
- `tools/levels.py`, `stages.py`: corridors, chases, cart ride, arenas (geometry, collision and objects)
- `tools/mesh.py`, `rend.c`: polygon renderer and light baker
- `tools/sprites.py`, `sprites2.py`: 3D models rendered to sprites
- `tools/enc.c`, `encode.py`: reversible tile-stream encoder
- `tools/music.py`, `screens.py`, `build.py`: tunes, screens, ROM banks
- `src/main.c`: the game (SDCC + devkitSMS)
- `tests/`: controller-only bot, full campaign test, tests inside Genesis Plus GX and Gearsystem
- `web/`: emulator core for tests and web player. Z80 core by Nicolas Allemand (MIT, LICENSE.z80)

## Build
Needs SDCC >= 4.2, devkitSMS in ~/.devkitsms, gcc, python3 with numpy and Pillow.

    mkdir -p gen shots
    gcc -O3 -march=native -ffast-math -shared -fPIC tools/rend.c -o tools/rend.so -lm -lpthread
    gcc -O3 -march=native -ffast-math -shared -fPIC tools/enc.c -o tools/enc.so
    gcc -O3 -shared -fPIC -fvisibility=hidden web/emu.c web/z80.c -o web/emu.so
    cp ~/.devkitsms/lib/crt0_sms.rel gen/
    STR=.15 python3 tools/encode.py 64,262,240,220,120 render
    python3 tools/sprites2.py && python3 tools/screens.py && make

1 MB edition: in a second copy of the folder, `export LITE=1` and use `STR=.13 python3 tools/encode.py 54,262,340,340,600 render`.

Not tested on real hardware.
