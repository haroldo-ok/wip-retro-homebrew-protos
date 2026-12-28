# Cinderwell 2.2

A prerendered roguelite choose-your-own-adventure for the Sega Master System.
4 MB ROM (Sega mapper, 256 banks, battery RAM). Same speed on 60 Hz and 50 Hz consoles. One joypad.

## Controls
D-pad: menus and doors. Button 1: confirm. Button 2: confirm in text and plain menus, back elsewhere.
Hold button 2 to hurry animations you have already seen. PAUSE: status, relics, options, save and quit.

## Change it
Read MODDING.md. In short: edit the text files in `game/`, then `make play` (terminal) or `make` (ROM; run `make setup` once first).

## Layout
- `game/`  enemies, rooms, levels, heroes, relics, numbers and story as plain text; `tools/content.py` turns it into C and checks it
- `src/main.c`, `src/engine.h`  fixed 32K: engine, combat, saves, the run loop. `src/content.c`: the tables made from `game/`
- `src/rooms.c`  bank 2: doors, debts, and the rooms made from `game/rooms`     - `src/meta.c`  bank 3: rim, bestiary, PAUSE, endings
- `src/video.c`  tear-free animation player               - `src/game.h`  shared declarations and the bank rule
- banks 4-5 sound and companion sprites, 6-7 and 254-255 text, 8+ animation streams, then tiles, 250-253 an index for the ROM editor
- `tools/`  `render.c` 3D renderer, `config.py` clip list, `encode.py` palettes/dither/deltas, `audio.py` music, `text.py` text banks, `mkrom.py`
- `sim/play.c` the game in a terminal, `sim/bot.c` balance bot, `sim/retro.c` runs the ROM in a libretro core (edit its header path)
- `build/frames/`  the finished footage, so pictures can be re-encoded without rendering for 20 minutes

## Suspending
A run is saved at every step (`run_fields[]` in main.c) and every menu choice since is logged. Resuming replays the log
unseen (`replay`), and nothing inside a run reads the clock, so the same moment comes back with the same luck.
`make bot` proves it: thousands of runs with random power cuts must end exactly like the same runs without them.
New rooms get this for free as long as choices go through `menu()` and chance through `rnd()`.

Calling across banks: use BANKED(bank, call). Anything in the fixed area that maps slot 2 restores it before returning.
Story text is in game/story.txt and the endings are in meta.c: spoilers.
