# Tideline GT, streamed edition (Sega Genesis / Mega Drive)

A Genesis version of the branching-route coastal racer, built from the Master System source, with the 32X version as a reference.
`TidelineGT-Stream.bin` is the 4 MB cartridge image (battery-backed records, NTSC and PAL).

**Controls:** left/right steer, B or C (or up) accelerate, A or down brake, Start pauses (A then quits).
Tap brake while steering at speed to drift. Pass traffic closely for a boost; close calls and drifts chain into a multiplier.
Keep left or right of the sign at a fork to pick the next course.

**Carried over:** Grand Tour, Rival Duel against Marlow, Time Attack on all 8 courses, 3 levels, 3 cars, 8 routes, 2 endings,
4 tunes or engine only, records with initials, route map between legs, demo mode. Handling, clock and scoring use the same constants.

## How it works
- **Course stream** (`tools/scene.cpp`, `tools/models.h`, `tools/stream.cpp`, `tools/bits.cpp`, `src/road.c`, `src/fill.s`): ground, banks, canyon walls,
  tunnels and every roadside object (trees, houses, signs, gantries, lanterns, towers...) are 3D models drawn together on the PC, one 352-pixel-wide picture
  for every 2.2 m of every course and both roads of every fork. There are no scaled scenery sprites. Each course has 15 ground colours and 15 for its models.
  The encoder keeps only the tiles and map cells that change, about 400 bytes a step after bit packing. New tiles are built from shared one-bit masks: one
  for two colours, two for four colours, with 256 colour sets a course.
- **Player:** the 68000 unpacks up to four steps ahead while it waits for the video blank (`road_work`), makes the tiles for the next two, and changes the map
  in one blank. It shows two steps in one frame if it has fallen behind.
- **Camera:** it stays at a fixed height on the centre line, so the pictures can be made in advance. Per-line scrolling leans the picture slightly
  as the car moves sideways. Traffic uses the projection that drew the pictures; a table made with them says which stretches of road are in view, so a car
  behind a bend or a house stays hidden. The scene advances at most about 28 steps a second at top speed; cars, scrolling and the panel move at up to 60.
- **Cars** are the only scaled sprites: they are drawn from 3D models at each size and angle, because traffic can be anywhere.
- **Panel:** sprites over a small tile canvas, because the canyon walls need the whole screen.
- **Sprites** (`src/video.c`): vehicles and scenery are 3D models rendered at up to 19 sizes. A ring-shaped cache streams
  only the sizes on screen into video memory.
- **Pacing:** rules run 30 times a second and the picture is interpolated to 60 (or 50). If a frame
  overruns, the scenery range shortens for a moment.
- **Cartridge:** code, music and samples sit below 2 MB. Only the course stream shares addresses with the save RAM, and it is not read while saving.
- **Sound** (`tools/snd.py`): the original melodies re-scored for five FM voices, two PSG voices and a sampled drum kit, with new
  solos and a key change, played by SGDK's XGM2 driver. The engine note is the PSG noise generator, driven from the 68000.

## Build
Needs SGDK 2.12 in `$GDK` (build its library with `EXTRA_FLAGS=-fno-store-merging` when using a newer GCC), m68k-elf-gcc on the PATH, Java, g++ and python3 with numpy.
`sh build.sh all` draws the art and the courses (about 1 GB of temporary files in `gen/`, about 6 minutes), encodes the stream, compiles the music and builds `out/rom.bin`. `sh build.sh` rebuilds the code only.
`make EXTRA_FLAGS="-DAUTOSTAGE=5 -DAUTOTOUR"` makes a self-driving test ROM (the bits of AUTOSTAGE choose the turns).

## Tests (Genesis Plus GX, headless)
`tests/run.sh` plays scripted input and saves pictures; `tests/stages.sh` drives every course; `tests/tour.sh` drives a whole tour;
`tests/streamref.py` decodes the stream on the PC and compares it with the console's memory; `tests/speed.sh` shows where the time goes
(it needs a Genesis Plus GX build that counts cycles per address).
Results: autopilot Grand Tours to two endings, menus, pause, initials entry, a 14,000-frame random-input run and 50 Hz mode. The terrain map in console memory
matched the PC decoder cell for cell at the points sampled, including after forks. On two autopilot tours 89% and 88% of frames arrived on time (Lantern Causeway alone: 89%)
at 60 Hz; the rest were held one frame longer or more.

## Not verified
Real hardware, other emulators, and how the music sounds by ear (levels and pitch were measured, not listened to).

`orig/` holds the Master System course data, tunes and font this version is generated from. MIT licence.
