# Volt Orchard
Original pinball for the Sega Master System, with four tables (864 KB ROM, Sega mapper, battery save).
**To change the game, read [MODDING.md](MODDING.md), or open `editor.html` to drag the parts of a table around.**
To try it on a real console or with friends, see [TESTING.md](TESTING.md).

## Controls
| Pad | Title screen | In play |
|---|---|---|
| Left | Change table | Left flipper (and Lantern Row's upper flipper). With Up held: nudge left |
| Right | Change table | Right flipper (and Frost Line's upper flipper). With Up held: nudge right |
| Button 1 | Start, one player | Right flipper; hold and release to launch |
| Button 2 | Start, two players | Right flipper; hold and release to launch |
| Down | Change difficulty | Hold and release to launch |
| Up | Change difficulty | Nudge up (three quick nudges tilt the table) |
| Pause | How to play, then a tour of the table | Pause |

In a two-player game player 2 can use either pad.

## Rules
- **Goals:** each table has five. The panel shows the current one, and pictures on the table light up as
  you finish them. The fifth starts the **finale**: 60 seconds, scores x3, and lost balls are replaced.
- **Finales:** Volt Orchard - hit all five shots once. Frost Line - deliver eight loads with ramps, loops
  and the tunnel. Lantern Row - 25 hits, then the stall.
  Sky Harbor - six skyway, loop or gull trips, then the dock. Winning pays 1,000,000 (x1).
- **Targets** (V-O-L-T, R-A-I-L, G-L-O-W, W-I-N-D) light the hole. Shoot it for the table's own mode or
  two-ball multiball; they take turns. During multiball every ramp is a jackpot.
- **Table modes** (30 seconds each): Volt Orchard's Storm scores everything x3. Frost Line's Express has a
  prize that drops every second until you hit a ramp. Lantern Row's Rush Hour asks for five shots in order.
  Sky Harbor's Tailwind fills a jackpot with every hit; a skyway or the dock cashes it.
- **Ramps** in the lit order make combos. Three on one ball earn an extra ball.
- **Top lanes** raise the bonus multiplier. Dropping the launch straight into one is a skill shot.
- **Side targets:** the right pair arms the left outlane kickback, the left pair makes bumpers worth more.
- **Best five** scores with initials are kept for each table and difficulty.
- **Tournament** (the fourth difficulty) gives everyone the same luck and no extra balls, with its own lists.

## Build
Needs SDCC 4.2+, devkitSMS (set `DK` to a folder with `include/`, `lib/`, `bin/`), Python 3, numpy and Pillow.
Run `make`. `make test` runs the automatic tests with the `smstest` emulator.
