# Changing Cinderwell

Pick the smallest tool that does the job:

| You want to change | Use |
| --- | --- |
| words, names, life, damage, prices, colours | the workshop page, straight on the finished ROM. Nothing to install |
| rooms, new enemies, levels, story | the text files in `game/`, then `make` |
| pictures and animations | PNG files in `art/`, then `make art` |
| how fighting or relics work | the C in `src/` |

## Start

You need Linux, macOS or Windows with WSL, plus `make`, `gcc` and Python 3.

    make play              the game in your terminal. Works at once, no console tools needed
    make play ROOM=altar   every door leads to the altar
    make setup             once: installs the console compiler
    make                   builds cinderwell.sms
    make try ROOM=altar    builds cinderwell-try.sms, where every door leads to the altar

If you mistype something, `make` says which file and line, what is wrong and what it could have been. `make check` only looks for mistakes.

## The files in game/

    enemies.txt   life, damage, trick, tint and texts. Add a [section] at the end for a new enemy
    levels.txt    doors per level, who you fight, who the boss is, corridor lines
    heroes.txt    relics.txt    story.txt
    numbers.txt   prices, chances, vows, cinders
    rooms/        one file per room

After changing numbers, `make bot` plays 92,000 runs in a few seconds and shows how often each kind of player wins.

## Make a room

    make room NAME=kitchen

This writes `game/rooms/20-kitchen.txt`, which already works. The top describes the room, and what follows `---` happens in it:

    map name: MARKED: a kitchen
    picture: camp
    hint: Something is boiling.
    hint: Onions. Definitely onions.
    hint: A spoon taps the side of a pot.
    ---
    say A pot of soup, and nobody near it.
    choose:
      * Eat it
        chance 60 + luck/2:
          heal maxlife/2
          tell It is very good soup.
        else:
          hurt 4
          tell It was not soup.
      * Take the ladle  (5 gold)
        if gold < 5:
          tell You cannot afford a ladle. Few can.
          done
        take gold 5
        give might 1
        tell It has a good weight. +1 Might

Indent with spaces. `#` starts a comment line. Delete a room's file to remove it (fight, camp, ice, vault and bedroom must stay).

**Settings:** `map name`, `picture`, at least three `hint` lines, and if you like `appears when: level >= 2 and gold > 10`.
`secret: yes`, `code` and `bot` belong to the original rooms.

**Telling**

    say TEXT                 shows it (use before choose)
    tell TEXT                shows it and waits for a button
    say one of:              picks one of the "- " lines below it. tell works too
    page next                shows the next journal page (or page 1 to page 6)

`{gold}` in a text is the amount from the last `give gold`. `\n` starts a new line. `@ & $ * #` draw the cinder, oil, coin, tonic and heart icons.

**Choosing and chance**

    choose:                  2 to 9 options, each starting with "* "
      * when crown: Give the crown back        an option that is only there if something is true
    if gold >= 10 and not crown:     else if ...:     else:
    chance 40:               40 times in 100. chance 40 + 8*wit: and chance 50 + luck/2: also work
    coin toss:               one in 3:
    roll trap 30             decides now, so you can ask "if trap:" later
    repeat:                  loops. "again" goes back to its start, "leave" goes out of it
    done                     ends the room

**Doing**

    give gold 10-20    give might 1    wit, luck, oil, maxoil, maxlife    give tonic    give relic
    take gold 5        might, wit, luck, oil, maxlife, tonic                fill oil
    heal 6             heal maxlife/2 + 4        hurt 5        hit 8 with act2  (hurts on the animation's impact)
    fight mimic for relic      also: for reward, for nothing; "fight spider hard for reward". It ends the room
    play act           plays the picture's animation     picture camp    changes the picture
    sound clang        wait 20        meet wisp        meet tam
    code ...           one line of C, if you must

**Remembering**

`set soup = 1` makes up a value that lasts for the run and is saved with it. Any room can ask `if soup:`. There is space for 8, from 0 to 255.
`let bet = 10` lasts only until you leave the room.

The game's own values can be asked too: `level door gold life maxlife might wit oil maxoil tonics luck kills hero crown robbed returned
mouth debt borrowed paid pedlar journal respect wisp tam met_tam saw_bedroom`, and `carrying lens` for a relic.
`set robbed = 3` sends something after the player in three rooms. `set journal = level + 1` marks the doors on this level and the next.

## Use your own pictures

Put numbered PNGs in `art/PICTURE/ANIMATION/` and run `make art` (under a minute, plus the build):

    art/altar/act/01.png 02.png ...      replaces one animation
    art/kitchen/idle/01.png ...          a new picture for rooms. idle loops; act and act2 are optional

- Any size works; they are cut to 256x112. Up to 24 per animation, and 6 to 10 is typical.
- Each picture (all its animations together) gets 16 of the console's 64 colours. If you replace only some animations, they use the colours it had.
- To replace an enemy, use its id: `art/murk/idle`, `appear`, `attack`, `strike`, `flare`, `guard`, `attack2`, `crit`, `charge`, `die`.
- `act` should start and end near the first idle picture. In `act2`, damage lands about halfway.
- The ROM is nearly full. If yours does not fit, all footage is made slightly rougher until it does.

Remove the folder and run `make art` to get the original back. Animation speeds and sounds are in `tools/config.py`. The original footage is 3D code in `tools/render.c`.

## Bring changes from the workshop page

On the page: My changes, then Download changes.json. Save it as `game/changes.json` and run `make`. It goes on top of the text files, so delete it if you would rather edit those.

## Change the rules in C

- `src/main.c`: fighting (`rounds`), enemy tricks (`special`), relic effects (search `R_BELL`), saves, the order of a run
- `src/rooms.c`: the pedlar, fights, the vault, doors and debts. `src/meta.c`: the rim, PAUSE, bestiary and endings
- Text in C goes inside `T("...")`. Choices go through `menu()` and luck through `rnd()`, or resuming a run will break
- Then run `make bot` (it also proves that resuming works) and `make test`. The tests follow the original game, so big changes to it will fail some of them

A run suspended in one version is dropped if rooms, enemies or remembered values were added since. Progress always stays.
