# HAVOC HELIX for Sega Mega Drive / Genesis

Port of the Master System game, rebuilt with SGDK. ROM: `havoc_helix_md.bin` (4 MB, no mapper, 8 KB battery save).

## Controls
- B: accelerate. A or C: Volt boost. Left/Right: steer. Down: brake.
- Start: pause (then A+B quits, Up toggles an engine sound).
- Menus: A or Start confirms, B goes back.

Rules, rivals, physics steps, workshop, difficulty levels, time-trial ghost and records follow the original (`README_original.md`).

## Rebuild
Needs SGDK 2.12 with a matching m68k gcc in `$GDK`, Java, gcc, Python 3 with numpy, Pillow and cairocffi.

    make                       # ROM from the ready-made files in res/
    cd tools && ./assets.sh    # re-render every circuit, sprite and song first

- `tools/track.py`, `themes.py`: circuits, scenery and colours. `frames.py` renders every position, `palfit.py` fits two palettes.
- `tools/codec.c`, `stream.py`: the circuit codec. `src/decode.s` is the 68000 side.
- `tools/side.py`: per-position data (rival projection, sky plane, sun and clouds, map).
- `tools/sprites.py`, `gfx.py`: cars, effects, dashboard, logo. `tools/songs.py`, `fm.py`: music data and FM arrangement.
- `src/video.c` picture engine, `race.c` the race, `ui.c` dashboard and text, `main.c` front end.
