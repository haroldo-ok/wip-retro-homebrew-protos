# Hollow Meridian 32X

The hover-tank game for the Sega 32X. It uses the original polygon models, arenas, rules and music from the Master System
and Mega Drive versions, but everything that moves is now drawn as real polygons while you play instead of prerendered sprites.

ROM: `rom/HollowMeridian32X.32x` (3 MB, with battery RAM for scores and settings). Needs a Mega Drive / Genesis with a 32X, or an emulator with 32X support.

## Controls
| Pad | Action |
| --- | --- |
| D-pad | drive and turn |
| B | cannon (hold for autofire) |
| C | homing missile, once the red bracket is on a target |
| A + Up | thrust |
| A + Left / Right | strafe |
| X / Z, Y (6-button) | strafe, thrust |
| MODE (6-button) | cockpit / outside view |
| Start | pause; then C changes the view, A + B + C quits |

## What is new compared with the Mega Drive version
- Real-time 3D: any angle and distance, light from each sector's sun, distance haze, translucent shadows and smoke, machines
  that bank in turns and break into their own armour plates
- 256 colours: the six 360-degree skies, title, ending and cockpit rendered again; perspective ground texture per sector
- Outside view behind your own tank
- LAST STAND: endless waves through all six arenas, a guardian every third wave, own best score and wave in battery RAM
- HANGAR: look at every machine up close
- New guardian in sector 4 (Tempest gunship); up to 6 hostiles at once (was 4); 14 obstacles per sector (was 10)
- Ground machines keep apart; gun upgrades are kept between sectors and lost with the tank
- Stereo effects placed by direction and distance, 22 kHz effects; music on the FM and PSG chips with sampled drums on PWM
- Rocks, crystals and wreckage on the ground, scorch marks, embers / snow / rain per sector, range readout on the lock

## How it works
- `src/geom.c` models to screen polygons, `src/render.c` + `src/loops.s` drawing, `src/view.c` frame set-up and hand-over between the CPUs
- Both SH-2s share every frame: ground and sky rows are claimed from opposite ends, queued models likewise, then one processor
  draws the even lines of all objects and the other the odd lines
- `tools/models32.py` prepares each model: hidden faces removed and a ready-sorted face list for each of 32 headings, so there is
  no sorting or depth buffer at run time
- `src/sound.c` eight-voice stereo mixer in the slave's DMA interrupt; `md/main.c` 68000 program (pads, FM / PSG music, battery RAM)
- `src/game.c` rules, from the Mega Drive version, still 60 steps a second whatever the frame rate

## Build
Needs Chilly Willy's 32XDK in `/opt/toolchains/sega` (or set `GENDEV`) and Python 3.

    make          # rom/HollowMeridian32X.32x
    make art      # optional: renders all art again (gcc, numpy, scipy, Pillow; about a minute)

## Tests
`tests/play.sh ROM ELF SCRIPT OUTDIR` plays a script in PicoDrive without a display (`CORE=` path of picodrive_libretro.so) and saves screenshots.
`make OBJ=obja ROM=rom/auto.32x EXTRA="-DAUTOPLAY=1"` builds a version that plays itself (1 = campaign, 2 = last stand; it cannot be destroyed).
Add `-DFAST=4` for four times the speed, `-DSTARTVIEW=1` for the outside view, `-DPROF` for timings.

Tested in PicoDrive only. Not tested: real hardware, other emulators, sound by ear.

## Credits
Boot code, `32x.h` and the PWM DMA set-up come from Chilly Willy's and Victor Luchits' MIT-licensed 32X code (Doom 32X Resurrection).
