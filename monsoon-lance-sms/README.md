# Monsoon Lance
Original rotorcraft shooter for the Sega Master System (4 MB ROM, battery RAM for scores).

Needs SDCC 4.2+, devkitSMS in ~/.devkitsms, Python 3 with numpy and Pillow.

    gcc -O3 -ffast-math -shared -fPIC tools/rast.c -o tools/rast.so -lm
    make                          # about 8 minutes: rendering, then a slow optimised compile
    make ALLOCS=20000             # quicker compile
    make DEFS=-DBOT=1             # self-playing build for balance tests (0 easy, 1 normal, 2 hard)

- tools/world.py    3D polygon worlds, bosses and cameras
- tools/models.py, sprites.py    3D models rendered to sprites
- tools/encode.py   turns rendered frames into tile streams
- tools/intro.py    the opening film
- tools/music.py    tunes and sound effects
- tools/pack.py     enemy waves and ROM data
- src/main.c        the game
