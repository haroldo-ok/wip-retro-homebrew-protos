# Testing checklist

## What has been checked, and where
- Two emulators: `smstest` and Genesis Plus GX. The ball takes the same path in both.
- Genesis Plus GX set to Master System 1, Master System 2, Mega Drive, and a 50 Hz (PAL) console, two minutes per table each.
- Random memory contents at power-on, and bringing in best scores saved by version 4.
- **Not checked: any real console.** Please use the list below.

At 50 Hz the game runs correctly but about 17% slower.

## On a real console (flash cartridge, about 10 minutes)
The ROM is 864 KB, standard Sega mapper, with 8 KB of battery RAM.
1. Title: no wrong tiles or flicker; the lightning flashes; the music plays.
2. Pause on the title: three help pages, then the tour. A button returns to the title.
3. Play each table for two minutes. While the table scrolls, look for torn lines at the very top, wrong tiles
   along the top or bottom edge, and a score panel that moves (it must stay still).
4. Get a two-ball multiball. Is it smooth? Do balls or flippers blink when they are side by side?
5. Up, then Up with Left and Right: the ball moves that way. Three quick nudges tilt.
6. Pause during a game: music and ball stop, then go on where they were.
7. Make a best score, switch the console off for a minute, and check that it is still there.
8. If something is wrong, note the console model, the cartridge, the table and what you did. A photo helps.

## With friends (15 minutes each)
Give them the pad and explain nothing. Watch, and write down:
1. How long until the first launch? Did they find Down by themselves?
2. How long does a ball last? Under 20 seconds, several times in a row, is too short.
3. When a ball is lost, do they say "my fault" or "that's unfair"? Where was it lost?
4. Can they tell you what to shoot for after five minutes?

Then ask:
5. Which table would you play again, and which not? Why?
6. Is any song annoying after a while? Which?
7. What did you never understand?
8. From 1 to 5: how fair, how clear, how much fun?

| If you hear... | Try this in `settings/game.ini` |
|---|---|
| "It ends too fast" | `ball_save_normal` up, or `balls_normal = 5` |
| "The ball is too fast" | `gravity_normal` down to 7 |
| "I can't reach the top" | `flipper_power` up |
| "Nudging does nothing" / "is too strong" | `nudge_side` up / down |
