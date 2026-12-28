# VOLTA GORGE 32X
Real-time 3D port of the Master System air racer. ROM: `rom/volta_gorge.32x`

Controls: D-pad fly, A or C fire / select, B surge / back, Start pause / select.

## The Expansion
- Courses: Glacier Pass, Ember Foundry, Crown Citadel (sliding hazards, snow / embers)
- Craft: Mantis (podium in the Gorge Cup), Comet (15 km in Survival), Bastion (podium in the Frontier Cup)
- Cups: Gorge; Frontier (podium in Gorge); Grand Tour, six races (podium in Frontier)
- Modes: Cup, Single Race, Time Trial with ghost, Survival. Classes: Rookie, Pro, Ace (left-right in the mode menu)
- Pickups: green repairs, cyan shields one hit, orange gives three free shots
- Battery save: laps, records, class and unlocks. First-edition saves are converted

## Music
tools/songs.py holds the arrangements, tools/themes.py the melodies, tools/arrange.py the instruments and player format.
Checks: tests/levels.py (loudness), tests/mix.py (balance of each part), tests/loop.py (loops, tuning), tests/clip.py (race mix)

## Build
Chilly Willy's 32XDK (20220418) in /opt/toolchains/sega, plus g++, python3 and numpy: `make`
(`make BENCH=1` = uncapped benchmark build)

- src/core/  portable game + fixed-point renderer (also runs on a PC)
- src/mars/  SH-2 side. Master: rules, geometry, shared drawing. Slave: drawing, PWM mixer (DMA)
- src/md/    68000 side: pad, vblank clock, YM2612/PSG music, battery save
- tools/     bake.cpp (courses, craft), audio.py (FM tunes, PCM), orig/ (Master System asset code)

## Test
`sh build_host.sh` runs 9 full races on the PC and checks every frame against a reference rasteriser.
Emulator tests need PicoDrive's libretro core and `gcc tests/harness.c -o tests/harness -ldl`;
edit the core path at the top of each script: tests/play.py, tests/exact.py, tests/modes.py, tests/bench.py, tests/prof.py
(build/exact, needed by exact.py: `gcc -O2 -w -Isrc/core src/core/*.c gen/data.c tests/exact.c tests/raster_ref.c -o build/exact`)

Boot header and security block follow the 32X support code by Chilly Willy (via viciious/d32xr).
