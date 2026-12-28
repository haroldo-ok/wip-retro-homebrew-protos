"""Boots the ROM, walks through every mode with each machine, all arenas and the boss."""
import re,subprocess,sys
n=dict((m[1],int(m[2],16)) for m in re.finditer(r'DEF _(\w+) 0x([0-9A-F]+)',open('gen/game.noi').read()))
P,E=n['pl'],n['en'];o=['symbols gen/game.noi'];shot=[];A=o.append
def sc():shot.append(f'shots/v{len(shot):02d}.ppm');A(f'screenshot {shot[-1]}')
A('run 100\ntap 1\nwaituntil gmode == 6 200 w1\nrun 40');sc()
A('tap down\nrun 20\ntap down\nrun 20\ntap down\nrun 20\ntap 1\nwaituntil gmode == 3 400 w1\nrun 150');sc()
A('hold right\nrun 80\nhold none\nrun 90\ntap 1\nrun 20');sc();A('run 90')
A('pause\nwaituntil gmode == 6 300 w1\nrun 40\ntap up\nrun 10\ntap up\nrun 10\ntap up\nrun 20')
for st in range(4):
    A('tap 1\nwaituntil gmode == 1 200 w1\nrun 40' if st==0 else '')
    if st==0:sc();A('tap 1')
    A('waituntil gmode == 2 900 w1\nrun 60');sc();A('waituntil gmode == 3 400 w1\nrun 170')
    if st==3:A(f'poke {P+10:#x} 100\npoke {P+16:#x} 90 w1')
    for k in range(3):
        A(f'poke {P+10:#x} 100\nhold right\nrun 40\nhold right+2\nrun 14\nhold up+1\nrun 40');sc()
    A('hold none')
    if st<3:
        A(f'poke {E+10:#x} 0\nwaituntil pwins == 1 500 w1\nrun 300\npoke {E+10:#x} 0\nwaituntil stage == {st+1} 500 w1')
A(f'poke {E+10:#x} 1\npoke {E+20:#x} 0 w1\nhold 1\nrun 4')
for k in range(12):A(f'poke {P+10:#x} 100\nhold none\nrun 6\nhold up+1\nrun 24')
A('hold none');sc();A('print bossp w1');A(f'poke bossp 1 w1\npoke {E+10:#x} 0\nwaituntil gmode == 5 900 w1\nrun 60');sc()
A('expect unlocked == 1 w1\nrun 250\ntap 1\nwaituntil gmode == 6 400 w1\nrun 40\ntap 1\nwaituntil gmode == 1 100 w1\nrun 30\ntap up\nrun 40');sc()
A('expect sel == 3 w1\nexpectpace 0\nspmin')
open('tests/v4.txt','w').write('\n'.join(x for x in o if x)+'\n')
r=subprocess.run(['smstest','kilnstriders.sms','tests/v4.txt'],capture_output=True,text=True).stdout
print('\n'.join(l for l in r.splitlines() if not l.startswith(('ok: wait','screens','poke','pause'))))
subprocess.run(['python3','tests/sheet.py','shots/sheet.png']+shot)
