# Changing the game

You can change almost everything without touching the game's code. Edit a file, run `make`, and open
`volt-orchard.sms`. If you type something the game can't use, the build stops and says which file and
which line to fix.

| I want to change... | Edit |
|---|---|
| Ball speed, flipper strength, number of balls, scores | `settings/game.ini` |
| A table's words, goals, finale, combos, which song it plays | `tables/NAME/table.ini` |
| Where walls, bumpers, targets, ramps and sensors are | `editor.html` (drag them), or `tables/NAME/layout.txt` |
| The help pages, and each table's tour | `settings/howto.txt`, and `[tour]` in `table.ini` |
| How a table looks | `tables/NAME/art.py` |
| Songs | `music/NAME.txt` |
| Sound effects | the `fx=` list in `tools/music.py` |
| The rules themselves | `src/rules.c` |

## Five-minute changes
- **More forgiving game:** in `settings/game.ini` set `balls_normal = 5` and `ball_save_normal = 17`.
- **Floatier ball:** lower `gravity_normal` to 7. **Stronger flippers:** raise `flipper_power` to 38.
- **Original flipper feel:** set `fine_flippers = no`.
- **Another special mode:** in a `table.ini`, set `kind` under `[modes]` to `triple`, `hurry`, `orders` or `bank`.
- **Gentler nudges:** lower `nudge_side`. **Slower countdown:** lower `hurry_drop_per_second`.
- **New goals:** in a `table.ini`, change `event`, `count` and `text` under `[goal1]` to `[goal5]`.
- **New tune:** each line of a song is one bar, written as chord | bass | sixteen melody steps.

## Seeing a table
`make preview` writes a picture of every table to the `preview` folder. The right half marks walls (grey),
targets and gates (orange), sensors (green) and ramp paths (red = ramp 1, blue = ramp 2), with a pixel
ruler down the side. A table is 192 pixels wide and 448 tall.

## The visual editor
Open `editor.html` in any browser; it needs no installation and works on a phone.
1. Pick a table. Drag a part to move it, or tap it and drag its dots to reshape it. Drag empty space to scroll.
2. Watch **Checks**: it marks places where a ball could come to rest, blocked ramps and covered sensors.
3. **Try a ball** rolls a ball with working flippers. It is close to the game, not identical.
4. Press **Copy layout**, replace the text of the table's `layout.txt`, and run `make`.

`make editor` rebuilds the page from your current tables, for example after adding one.

**Pictures.** Sky Harbor draws itself from `layout.txt`, so a moved part takes its picture along. The other
three tables are painted by hand: a part you move there also has to be moved in `art.py`. To skip that, copy
`tables/4-harbor/art.py` over the table's own; the table then draws itself in Sky Harbor's style.

## Adding a table
1. `make new FROM=4-harbor TO=5-mytable` copies a table. The number sets its place in the menu.
2. Change the words in its `table.ini`, run `make`, and it is playable.
3. Run `make editor`, move things around and paste the result into its `layout.txt`.
4. Change its look in `art.py`: `THEME` holds the colours, `LETTERS` the lamps' letters. Everything the
   layout describes is drawn by `tools/kit.py`.

`layout.txt` is plain text, one part per line, and explains itself at the top. A ball is 11 pixels wide:
leave gaps of at least 16, and about 20 for a ramp entrance. The flippers, slingshots and everything below
y = 320 are shared by all tables.

## Limits
- The ROM must stay under 1 MB; `make` prints the size and stops if it doesn't fit. The four tables use 864 KB.
  A fifth that reuses much of another table fits. A completely different one adds about 144 KB, which just
  reaches the limit, so you may have to remove a table (move its folder out of `tables/`).
- Panel texts have 8 characters, help lines 28.
- Each table can show about 400 different 8x8 tiles. If the art needs more, the tools merge the most
  similar ones. A high "worst error" in the build output means you may see it.
- Best scores belong to a table's number, so adding or removing a table resets the saved lists.

## What each tool does
`tools/config.py` checks the settings. `tools/layout.py` reads the layouts. `tools/gen.py`, `tools/art.py`
and `tools/kit.py` build a table's collision maps and
pictures. `tools/music.py` builds the sound. `tools/pack.py` stores identical data once.
`tools/mktest.py` writes the automatic tests, which `make test` runs.
The tests expect the four original tables and their original settings.
