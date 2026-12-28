# Deep Vector 3-D (Sega Master System)
1 MB ROM, Sega mapper. Works with SegaScope 3-D glasses, red/cyan glasses, or none (title > VIEW).

Controls: D-pad steers, button 1 or 2 fires (hold for auto-fire), PAUSE pauses.
Title: up/down picks a line, left/right or a button changes it.

## Rebuild
Needs SDCC 4.2, devkitSMS in ~/.devkitsms, gcc, Python 3 with numpy and Pillow. From this folder:

    mkdir -p build cache shots gen
    gcc -O3 -march=native -ffast-math -shared -fPIC tools/tracer.c -o tools/tracer.so -lm
    python3 tools/worlds.py          # render every tunnel frame from polygons
    for w in 0 1 2; do python3 tools/vq.py $w; done   # compress to tile streams
    python3 tools/title.py           # stereo title picture
    python3 tools/pack.py            # sprites, music, banks
    bash build.sh

- tools/worlds.py: 3D level and obstacle models (must stay left/right symmetric)
- tools/sprites.py: ship, enemy, boss and effect models
- tools/music.py: tunes and sound effects
- src/main.c: the game; level scripts are script0 to script2
