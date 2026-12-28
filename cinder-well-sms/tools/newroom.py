"""make room NAME=kitchen -> game/rooms/20-kitchen.txt, a small room that already works"""
import sys,re,glob,os
n=(sys.argv[1:] or [''])[0]
if not re.match(r'[a-z][a-z0-9-]*$',n):raise SystemExit('usage: make room NAME=kitchen   (one lower-case word)')
have=glob.glob('game/rooms/*.txt')
if any(re.sub(r'^\d+-','',os.path.basename(f))==n+'.txt' for f in have):raise SystemExit(f'there is already a room called {n}')
k=max([19]+[int(os.path.basename(f)[:2]) for f in have if os.path.basename(f)[:2].isdigit() and int(os.path.basename(f)[:2])<90])+1
f=f'game/rooms/{k}-{n}.txt'
open(f,'w').write(f"""# {n}. Try it at once with:  make play ROOM={n}      The whole language is in MODDING.md
map name: MARKED: {n}
picture: camp
hint: Something you notice from outside the door.
hint: Another thing. One of these is shown at random.
hint: A third.
---
say one of:
  - What you see when you walk in.
  - The same room, told another way.
choose:
  * Take a chance
    chance 50 + luck/2:
      play act
      give gold 10-20
      tell It pays. {{gold}} gold.
    else:
      hurt 4
      tell It does not.
  * Leave
    tell You leave it alone.
""")
print(f'made {f}\nedit it, then:  make play ROOM={n}')
