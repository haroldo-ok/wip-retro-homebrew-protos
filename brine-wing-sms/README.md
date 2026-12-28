# Brinewing

An original vertical shooter for the Sega Master System (1 MB ROM, Sega mapper).
Seven seas, seven bosses, an illustrated intro and ending, and scrolling credits.

## Controls
- D-pad: move. Button 1: fire (hold) / confirm. Button 2: Pulse / back.
- PAUSE on the console: pause

## Modes
- Easy, Normal, Hard (set on the title): foe and boss strength, shot speed, damage, prices, starting pearls.
- The run is saved to battery RAM whenever you dock or launch; CONTINUE picks it up. Every briefing also shows a
  15-letter password, for emulators or carts without a battery.
- Sea chart: seas 2/3 and 4/5 are pairs. Visit both for more pearls, or dive straight on for 5000 points.
- Finishing unlocks Boss Rush and a harder second dive with the same ship.

## The ship
Each slot holds one item and every fitted slot fires together while button 1 is held.
- Bow gun: Needle, Fan, Tide, Lance, Coral (+1 secret). Power level 1-5.
- Stern gun: Wake, Gills, Spines, Mines, Crest. Power level 1-5.
- Left / right pod: Remora, Pilot, Lampry, Warden, Twin (+1 secret).
- Generator: guns and shields share its energy. The dock shows DRAW against GEN; if DRAW is higher, POWER runs down
  while you fire. The bow gun gets energy first, then the other slots, then the shield.
- Systems: shield cells, hull plates, recharge, fins, pearl magnet.
Changing an item trades the old one in at full value.

## In the water
- Cracked ground can be shot open for pearls. Two of these spots hide a secret weapon.
- Striped spiked blocks hurt; they line the fast currents from sea 2 on.
- Every boss moves and has its own trick. The TARGET bar shows the strength of its eye.

## Story scenes
Button 1 completes the text, then moves on. Button 2 skips. Leaving the title alone plays the intro.

## How the parallax works
The background is a single hardware layer. 16 tiles (32x32 px) fill every gap in the
terrain, and their graphics are re-uploaded every second frame (512 bytes, in VBlank)
from 64 pre-composited phases per level. Terrain scrolls at 1 px/frame, the middle layer
at 1/2 and the deep layer at 1/4. During boss fights the map stops and a second phase
set keeps both layers drifting. The status panel uses the VDP's vertical scroll lock.

## Code layout (1 MB, 64 banks of 16 KB)
main.c bank 0, always mapped | play.c bank 1 | data, maps, tiles, pictures, music banks 2-58 | boss.c bank 59 |
menu.c bank 60 | boss parts and mid-bosses bank 61 | banks 62-63 free.
`tools/link.py` stops the build if a code bank, the RAM or the 1 MB limit would overflow.

## Build
Needs SDCC 4.2+, devkitSMS in ~/.devkitsms, Python 3 with numpy and Pillow (tested on Python 3).
Unzip Remastered_Tyrian_Graphics.zip into `pack/`, then run `./build.sh`.
The ROM is written to `out/Brinewing.sms`.

`python3 tools/render.py` renders the score to a WAV for listening without the ROM.

## Credits and licence
- Code, ship, enemies, bosses, terrain, levels, story and music are original to this project.
- Explosion frames and the pearl shape are adapted (cropped, recoloured to the Master System
  palette, pearl reshaded) from "Remastered Tyrian Graphics" art by Daniel Cook (Lostgarden.com),
  https://lostgarden.com/2007/04/05/free-game-graphics-tyrian-ships-and-tiles/
  Licensed CC-BY 3.0: https://creativecommons.org/licenses/by/3.0/us/
  Daniel Cook does not endorse this project. Keep this credit if you share the ROM.
- No OpenTyrian code or Tyrian game data is used.
- Built with SMSlib and PSGlib from devkitSMS by sverx.
