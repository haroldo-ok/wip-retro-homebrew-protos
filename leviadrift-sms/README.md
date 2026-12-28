# Leviadrift 2.0
An original two-way scrolling shooter for the Sega Master System (512 KB, Sega mapper, 8 KB+ cartridge RAM for the high score).

Break every red seal on a drifting space beast, then fly into the open gate near its tail. Six beasts, two guardians, then it loops harder.

## Controls
- Title: Left / Right choose Easy, Normal or Hard; button 1 starts
- Left / Right: accelerate; press against your heading to roll and reverse
- Up / Down: move
- Button 1: fire (hold to repeat). Button 2: sonar pulse, clears enemies in view
- PAUSE: pause

## Reading the hide
- Striped horns are solid. Clip a corner and you are pushed aside; hit one squarely and you lose the craft
- Seals: some need two hits (they crack first). Slitted seals can only be hit while open
- Beacons (diamonds) light as you pass; you restart from the last one
- Radar (second line): dots are seals, diamond is your beacon, ring is the gate, white marker is you

## Capsules (destroy a whole wave)
W wide shot, S shield, P pulse, 1 spare craft

## Scoring
Quick kills raise a multiplier up to x5; near misses with shots keep it alive. Extra craft at 20,000 and every 30,000 after.

## Hazards
Geysers, rib sparks, turrets, quills, pistons, circling bones: one per beast. Guardians appear on beasts three and six when the last seal breaks.

## 50 Hz consoles
Detected at boot; the game logic and music run an extra step every fifth frame to keep the original speed.

## Build
SDCC 4.2+, devkitSMS (set `DEVKIT`), Python 3 with numpy and Pillow, DejaVu Sans Bold (logo only). `make`, then `make playtest`. `capture/` holds the autopilot and recorder used for balancing.
