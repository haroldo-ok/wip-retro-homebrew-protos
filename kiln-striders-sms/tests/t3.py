import re,subprocess,sys
n=dict((m[1],int(m[2],16)) for m in re.finditer(r'DEF _(\w+) 0x([0-9A-F]+)',open('gen/game.noi').read()))
P,E=n['pl'],n['en'];o=[];shot=[]
A=o.append
def sc(k):shot.append(f'shots/c{len(shot):02d}.ppm');A(f'screenshot {shot[-1]}')
def go(row,sel=0):
    A('waituntil gmode == 6 600 w1\nrun 30')
    A('hold 1\nrun 4\nhold none\nwaituntil gmode == 1 200 w1\nrun 60')
    for _ in range(sel):A('hold down\nrun 6\nhold none\nrun 20')
    A('hold 1\nrun 4\nhold none\nwaituntil gmode == 3 400 w1\nrun 140')
A('symbols gen/game.noi\nrun 100\nhold 1\nrun 4\nhold none\nwaituntil gmode == 6 100 w1\nrun 40');sc(0)
A('hold down\nrun 4\nhold none\nrun 6\nhold down\nrun 4\nhold none\nrun 6\nhold down\nrun 4\nhold none\nrun 10\nhold 1\nrun 4\nhold none\nrun 60');sc(0)
A('hold 1\nrun 4\nhold none\nrun 60');sc(0);A('hold 1\nrun 4\nhold none\nrun 60\nhold up\nrun 4\nhold none\nrun 20')  # training selected
for k in range(3):
    go(2,k)
    A(f'poke {P+16:#x} 100 w1\npoke {P+17:#x} 100 w1\npoke {P+22:#x} 100 w1')
    A('hold 1+2\nrun 12');A(f'expect {P+13:#x} == 7 w1');sc(0)
    A('hold 1+2+up\nrun 4');A(f'expect {P+13:#x} == 9 w1');A('hold none\nrun 34');sc(0);A('run 24');sc(0);A('run 60')
    A(f'poke {P+17:#x} 100 w1\npoke {P+25:#x} 0 w1\npoke {P+22:#x} 0 w1\nhold 1+2\nrun 12\nhold 1+2+right\nrun 6\nhold none\nrun 12');sc(0)
    A('run 60\nhold down+2\nrun 6\nhold none\nrun 4\nhold 1\nrun 4\nhold none\nrun 40\nhold up\nrun 40\nhold none');sc(0)
    A('hold 2\nrun 4\nhold none\nrun 14\nhold down+1\nrun 4\nhold none\nrun 10');sc(0)
    A('run 60\nhold up+2\nrun 8\nhold none\nrun 4\nhold up+1\nrun 6\nhold none');sc(0)
    A(f'run 60\nprint {E+10:#x}\nprint slow w1\nprint frames30\npause\nrun 90')
A('expectpace 0\nspmin');open('tests/t3.txt','w').write('\n'.join(o)+'\n')
r=subprocess.run(['smstest','kilnstriders.sms','tests/t3.txt'],capture_output=True,text=True).stdout
print('\n'.join(l for l in r.splitlines() if not l.startswith(('ok: wait','screens','poke','pause'))))
subprocess.run(['python3','tests/sheet.py','shots/sheet.png']+shot)
