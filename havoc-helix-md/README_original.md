# HAVOC HELIX (Sega Master System)
An original stunt racer. Every circuit view and car sprite is pre-rendered from 3D polygon models.

## Play
Load `havoc_helix.sms` (4 MB, Sega mapper, 8 KB battery save) in an emulator that accepts 4 MB Master System ROMs.

- 1: accelerate / confirm. 2: Volt boost / back. Left, Right: steer. Down: brake. Pause: pause (then hold 1+2 to quit, or press Up to swap the third music voice for an engine sound).
- Stay near the centre line in loops and helixes to charge Volt. Ramming also charges it.
- Stretches without side walls: you can fall off. Ramps: keep your speed above about 130 km/h or you drop into the gap.
- Hull empties when you hit walls or rivals. Crossing the line repairs some of it.

## Modes
- Single race: three laps against five rivals, on any of six circuits.
- Havoc Cup: six races. Spend your winnings in the workshop between them on grip, power or armour (three stages each, costing 4, 6 and 9).
- Time trial: no rivals. Your best lap is saved with its ghost, a see-through car that drives it again. Pause, then hold 1+2 to leave.
- Records: best lap and best race for each circuit, kept in the cartridge's battery save.
- Canyon Dusk, Docks Dawn and Glacier Night are mirrored circuits with their own time of day.

## Racing
- Level: press Up or Down on the car screen for Easy, Normal or Hard.
- Boost pads (arrows on a dark strip) give free speed. The long ones sit beside unguarded edges.
- Repair strips (a cross) mend the hull. Oil (black) takes away grip and throttle for a moment.
- Slipstream: sit close behind a rival to gain top speed.
- The arrow near the bottom of the view shows the closest car behind you and which side it is on. It turns red and blinks when it is about to reach you.
- Rivals: EMBER drives a clean line, WASP blocks, TUSK rams, VEX charges from behind, GLINT is fast but fragile.

## Rebuild
Needs SDCC 4.2+, devkitSMS in `~/.devkitsms`, gcc, Python 3 with numpy.
`make` renders the circuits and sprites, encodes them and links the ROM. `make test` runs the scripted playtest.

- `tools/track.py` circuits and scenery; `tools/cars.py` car models; `tools/art.py` title and menus
- `tools/rast.c` polygon renderer; `tools/enc.c`, `tools/build.py` tile-stream encoder and ROM data
- `tools/music.py` the original soundtrack and its offline synth; `src/sound.c` the player; `tools/ost.py` renders it to audio
- `src/` game code (C and Z80 assembly)
