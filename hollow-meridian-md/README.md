# Hollow Meridian for Mega Drive / Genesis

A remake of the Master System hover-tank game for the 16-bit machine, built with SGDK. The art is rendered again
from the original polygon models at Mega Drive resolution; the music, effects and game code are new.

## Controls
- D-pad: drive and turn
- B: cannon (hold for autofire)
- C: homing missile, once the red bracket is on a target
- A + Up: thrust. A + Left / Right: strafe. Both drain THRUST.
- X / Z (6-button pad): strafe directly. Y: thrust
- Start: pause

Title menu: difficulty, how to play, and a jukebox (Left / Right picks a tune, B plays it).
Best score and difficulty are kept in battery RAM.

## What changed from the Master System version
- 320x224 at 60 frames a second (was 256x192 at 30), 61 colours, horizon that tilts as the tank leans
- 16 sprite sizes and 24 headings per machine (was 8 and 16), contact shadows, new explosions, sparks, smoke, dust
- Up to 4 hostiles at once, two guardians (sectors 2 and 4, sector 6), homing missiles, gun upgrades, score multiplier,
  three difficulty levels, sector report, attract demo
- 9 looping FM tracks with sampled drums plus 2 jingles (was one tune in two arrangements), 15 effects, 7 spoken lines
- Removed: the SegaScope 3D glasses mode (no Mega Drive equivalent)

## Build
Needs SGDK 2.12 (`GDK` set), Java, an m68k GCC, gcc, Python 3 with numpy and Pillow, and espeak-ng for the voice.

    make art      # optional: renders all pictures again, several minutes (cached in .cache, FRESH=1 redoes everything)
    make sound    # optional: writes the music (VGM) and effects (WAV) again
    make          # out/rom.bin

- `src/game.c` rules and AI, `src/main.c` drawing, screens and input, `src/sound.c` audio
- `tools/build.py` art conversion; `tools/scenes_md.py`, `tools/models_md.py` new ground, bosses, explosion
- `tools/music.py` the score, written as note text; `tools/sfx.py` effects and voice

## Tests (Genesis Plus GX, no display needed)
`tests/run.sh CORE.so` plays with a scripted pad, then lets the game play itself through all six sectors
(`make EXTRA_FLAGS=-DAUTOPLAY`, in which the tank cannot be destroyed) and prints progress and frame rate.

Not verified: real hardware, other emulators, PAL timing (the game runs about 17% slower at 50 Hz).
The ROM is just under 4 MB and has save RAM, so a flash cart must support the standard $A130F1 save switch.
