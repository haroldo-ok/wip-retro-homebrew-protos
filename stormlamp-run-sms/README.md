# STORMLAMP RUN 2.0 (Sega Master System)
An original interactive film in the manner of adult 1990s cel animation: watch the scene, make the move in time.
Story, cast, machines, chapters, art, animation, code and music were made for this project.

## Playing
Left/Right steer, Down brake, 2 boost, 1 lamp, Pause pauses. 1 or 2 skips films.
- Cues: single moves, two-step moves, holds, hammering, and either-way choices (one side is faster but shakes the lens)
- LENS gauge: late moves and wrecks damage it; what is left decides the ending
- Two forks: Cliff Road or The Old Tunnel, Iron Harbor or The Viaduct
- Modes: Normal, Hard, No Cues (read the scene and the dialogue)
- Scores, settings and reached chapters are saved to cartridge RAM. Runs at the right speed on 50 and 60 Hz consoles.
ROM: 4 MB, Sega mapper with 8 KB+ battery RAM. Uses SMSlib and PSGlib from devkitSMS (sverx).

## Building
- `src/main.c` game; `tools/render.c` chapters, dialogue, 3D exteriors; `tools/art.py` drawn shots; `tools/film.py` assembles them
- `tools/encode.c` film encoder; `tools/music.py` soundtrack; `tools/assets.py` font, icons, tables
- `make` (gcc, python3 with numpy, pillow, cairocffi, a DejaVu font, SDCC 4.2+, devkitSMS in ~/.devkitsms); `make playtest` needs `smstest`
