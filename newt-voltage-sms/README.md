# Newt Voltage 3.0

An original robot action platformer for the Sega Master System (512 KB ROM, battery save, 60 and 50 Hz).

## Controls
- D-pad: walk
- Button 1: spark. Hold to charge (two levels), release to fire. With a copied weapon: use it
- Button 2: jump. Against a wall: kick off
- Double-tap left/right, or Down + 2: dash. Jump during a dash for a long leap
- Down + 1: next weapon
- Pause: pause; left/right picks a weapon while paused
- Title screen, left/right: Easy, Normal or Hard

## Structure
Intro stage, city power grid (8 districts in any order), 4 Spire floors, a final machine, ending.
New parts arrive after 2, 4 and 6 districts: air dash, faster charge, thicker shell.
Cleared districts can be replayed until all eight are free.
A red "!" always means an attack is about to land.

## Spoilers
Weaknesses - Harrow: Steam. Old Boiler: Frost. Vane: Anchor. Chiller: Sickle.
Dredge: Signal. Semaphore: Beam. Prisma: Scrap. Magna: Gust. Final machine: Anchor (only while its eye is open).
Each district hides an armour plate (+1 health) in a sealed cupboard near the ceiling.
Any copied weapon breaks the cracked wall; the spark does not.

## Building
Needs SDCC 4.2+, devkitSMS (in `~/.devkitsms`), Python 3 with Pillow.

    make          # generates assets, builds newt-voltage.sms
    make reach    # proves every stage can be completed (needs gcc)

- `src/player.c` movement, `src/main.c` core, `src/action.c` enemies and set pieces, `src/boss.c` bosses and drawing, `src/screens.c` menus and story
- `tools/art.py` sprites, `tools/bg.py` scenery, `tools/levels.py` levels, `tools/audio.py` music and effects
