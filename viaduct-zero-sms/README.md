# Viaduct Zero

An original vertical road shooter for the Sega Master System. Its name, art, zones,
enemies, bosses and music were all made for this project.

## Play

Run `viaduct_zero.sms` (256 KB, with cartridge save RAM) in any Master System emulator, or from a flash cart.

- D-pad left/right: steer. Up: race. Down: brake. Racing earns points.
- Button 1 (hold): fire. Button 2: bomb. PAUSE: pause.
- Title menu: START, OPTIONS (difficulty, bomb glow, sound test, erase scores), SCORES.

**Road.** Rails stop you from steering over the sides, but if the road runs out under you, the rig falls.
On Easy and Normal a fall costs shield while you have enough of it; on Hard it costs the rig.
Ramps carry you over gaps. Oil makes you slide. Barriers hurt. Cracked road drops away when it
reaches the middle of the screen. The narrow lane of a fork holds crates.

**Weapons.** A weapon pick-up keeps changing its letter: take the one you want. The same letter again
raises its level. P pulse, H seekers, X lance (goes through everything), R rear guard.
Other pick-ups: S shield, B bomb, L extra rig.

**Score.** Chained kills multiply the score up to 5 times; a hit or a fall breaks the chain. Each zone ends with
bonuses for never falling and never being hit.

**Zones.** Every zone has two machines of its own, an event (tunnel, chase, wind) and a boss with side pods that can
be shot off, marked attacks and a second phase at half strength.

## Intro and ending

The intro (city, foundry, courier, departure) plays at power-on and again if the title is left alone
for about 25 seconds. Any button skips it. The ending plays after the zone 4 boss; there, a button
skips one picture at a time. Button 1 on the last screen starts a harder lap with the score kept.
The pictures are drawn by `tools/scenes.py`. Their movement is palette changes and a few sprites.

## How the parallax works

The console has one scrolling background layer, and the deck uses it. The lower layers are tiles
whose patterns are rewritten every frame (768 bytes), shifted against the hardware scroll:

- deck: full speed, hardware scroll
- mid layer (freeway, river, pipeline, conveyor): 1/2 speed, 16x32 px loop, mirrored
- far layer (city, canyon, sea, lava): 1/4 speed, 32x32 px loop, mirrored

Each 8 px column of art is stored twice in a row, so a vertical shift is only a different start
address. See `push_far`, `push_mid` and `scroll_step` in `src/main.c`. On the title screen the
hardware scroll is off, and all three layers, deck included, are animated tiles.

## Music

Ten original pieces: intro, title, one per zone, boss, zone clear, ending, and game over. They are written
as note lists in `tools/music.py`, which arranges them for the sound chip: lead with vibrato, bass with
a kick thump, chords / harmony / echo, and noise drums. The gun and pick-ups borrow only the third
voice, so the tune and bass keep playing.

## Tested

- `make test`: menus, options, saving across a reset, rails, throttle, falls, bombs, continues, records, and a whole
  game through the ending into lap two (driven by a test pilot with shields and rigs topped up, bosses shortened).
- The same run gives identical score, position and lives in Gearsystem and Genesis Plus GX.
- Not tested: real hardware, PAL consoles, tuning by human players, listening by ear.

## Build

Needs SDCC 4.2 or later, devkitSMS (set `DK` in the Makefile), and Python 3 with Pillow.
Run `make`. `tools/gen.py` generates all art, maps, enemy waves, music and sound effects.
`gen.py` also checks every road for unfair dead ends. `make test` runs the scripted playtest,
plus a run by a small built-in road follower (`auto.sms`, test only), and needs the `smstest` headless emulator.
