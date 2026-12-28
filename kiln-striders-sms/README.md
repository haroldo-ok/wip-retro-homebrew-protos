# KILNSTRIDERS
An original arena machine duel for the Sega Master System (2 MB ROM, Sega mapper, battery save).

## Controls
| Input | Action |
|---|---|
| D-pad | Walk |
| 1 | Shoot. Up close: melee, press three times for a combo |
| D-pad + 2 | Dash |
| Dash forward, then 1 | Ram |
| Dash sideways, then 1 | Heavy shot |
| Dash back, then 1 | Drop a mine |
| 2 | Jump. Again in the air: double jump, or air dash with the D-pad |
| 1 in the air | Heavy shot |
| Down + 1 in the air | Ground slam (breaks guards and pillars) |
| Hold 1 + 2, D-pad centred | Guard. Raise it just before a shot lands to reflect it |
| Guard, then left, right or down | Skill (uses heat) |
| Guard, then up | Super (needs full fury) |
| Pause | Pause. In Training: back to the menu |

| Machine | Skill | Super |
|---|---|---|
| Emberjack | Slag Trail: a line of burning pools | Anvil Quake: two rings of shots along the floor, jump them |
| Cobble | Bunker Plate: half damage, no flinching | Mortar Rain: shells fall on the rival |
| Heron | Slipstream: reappear beside or behind the rival | Glass Storm: a volley of homing shards |
| Quern (clear Arcade to unlock) | Reel In: drag the rival to you unless it guards | Millrace: a spiral of shots |

Gauges in the centre: heat (left) and fury (right). Pillars break and drop power-ups: repair, fury, overdrive (more damage).
Modes: Arcade, Survival, Training, Tutorial, Move List, and three levels. The best score and Quern are saved.
A `!` over a rival means a ram, slam or super is coming.

| Arena | Watch out for |
|---|---|
| Glazeworks | Kilns explode when destroyed and hurt anyone close |
| Salt Terrace | Gusts push everyone, more so in the air |
| Night Dock | Two cargo stacks slide on rails |
| The Crucible | Vents smoke, then erupt. Home of the Furnace Lord, who has a second phase |

## Soundtrack
| Where | Mood |
|---|---|
| Glazeworks | Driving D minor stomp |
| Salt Terrace | Bright, breezy G major |
| Night Dock | Cool, slower F sharp minor |
| The Crucible | Fast, menacing E minor |
| Title and menus | Slow, heroic A minor |
| Ending | Warm C major |
| Furnace Lord | Fast, driving C minor |

## How the graphics work
- `tools/mechs.py`: polygon models of the four machines and the boss, ray traced into sprites.
- `tools/assets.py`: polygon arenas rendered as 360-degree panoramas, the title scene, font and packing.
- `tools/render.c`: ray tracer, plus the floor rendered for 128 headings x 128 positions (17 headings stored, the rest by symmetry).
- `tools/songs.py`: the original soundtrack as a readable score. Edit notes here, then rebuild.
- `tools/music.py`: sound effects and score tables for the in-game music engine.
- `src/main.c`: drawing, music engine and game flow (fixed ROM).
- `src/combat.c`: moves, rival brains, arena hazards (bank 2).
- `src/menus.c`: menus and tutorial (bank 3).

## Build
Needs SDCC 4.2+, devkitSMS in `~/.devkitsms`, gcc, Python 3 with numpy and Pillow.
`make art && make`
