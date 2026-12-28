# BOUNDWELL
An original bounce-exploration game for the Sega Master System (4 MB ROM, Sega mapper).

Collect every coil in the room, then bounce through the flashing door. 16 rooms.

| Control | Action |
|---|---|
| Left / Right | turn (a tap is one 22.5-degree step) |
| Up / Down | thrust forward / brake and reverse |
| Hold 1 | build a higher bounce on each platform landing |
| Hold 2 | soft, low bounce |
| Pause | pause |

Title screen: 1 = timed run, 2 = relaxed (no timer). The white ring marks where you will land; the arrow points to the next goal.

## How it works
- Occlusion: each view lists the platforms that can stand in front of the craft, with their silhouettes. The game tests which ones really are in front, builds a per-pixel mask, and redraws covered pixels as a white outline with a see-through checkered body. While covered, the craft's picture updates at 30 Hz; the rules stay at 60 Hz.
- `tools/render.cpp` renders 4,608 flat-shaded polygon views (4 room models x 2 camera heights x 4 headings x 144 positions) plus the title, and packs them as 1-bit edge tiles. Four-way symmetry with palette rotation supplies the other 12 headings; mirroring and palettes turn 4 room models into 16 rooms.
- `tools/sprites.py` renders the craft, coils and landing ring from polygon meshes.
- `src/main.c` decodes views into a hidden buffer while rules, sprites and sound run in the 60 Hz frame interrupt. `src/logic.h` holds the rules.
- `tools/bot.cpp` proves each room can be finished; `tests/` replays its inputs on the ROM.

Build: SDCC 4.2+, devkitSMS in `~/.devkitsms`, g++, Python 3 with numpy and Pillow, then `bash build.sh`.

Not tested: real hardware, PAL consoles, emulators other than the bundled smstest.
