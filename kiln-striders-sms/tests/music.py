"""Plays every stage theme in the real ROM and compares sound-chip writes with the written score."""
import re,subprocess,json
n=dict((m[1],int(m[2],16)) for m in re.finditer(r'DEF _(\w+) 0x([0-9A-F]+)',open('gen/game.noi').read()));P=n['pl']+10
o=['symbols gen/game.noi','psglog gen/p_title.txt','run 2700','psgstop']
A=o.append
A('tap 1\nrun 60\ntap down\nrun 20\ntap 1\nrun 60\ntap 1')
ord_=['glaze','salt','night','crucible']
for k in range(4):
    A(f'waituntil gmode == 2 900 w1\nrun 20\npoke stage {k} w1\nwaituntil gmode == 3 400 w1\npsglog gen/p_{ord_[k]}.txt')
    for i in range(33):A(f'poke {P:#x} 100\npoke {n["en"]+10:#x} 100\nrun 120')
    A('psgstop')
    if k<3:A(f'poke {n["en"]+10:#x} 0\nrun 60')
A(f'poke {n["en"]+10:#x} 0\nwaituntil gmode == 2 900 w1\nexpectpace 0\nspmin')
open('tests/music.txt','w').write('\n'.join(o)+'\n')
r=subprocess.run(['smstest','kilnstriders.sms','tests/music.txt'],capture_output=True,text=True).stdout
print('\n'.join(l for l in r.splitlines() if 'FAIL' in l or 'RESULT' in l or 'spmin' in l or 'fast' in l))
ref=json.load(open('gen/score.json'))
per=lambda m:round(3579545/(32*440*2**((m-69)/12)))
for name in ['title']+ord_:
    st,steps,R=ref['mus_'+name];fr={};reg=[0]*8;lat=0
    for l in open(f'gen/p_{name}.txt'):
        f,b=l.split();f=int(f);b=int(b,16)
        if b&128:
            lat=b>>4&7;reg[lat]=b&15 if lat&1 or lat==6 else reg[lat]&0x3f0|b&15
        elif not lat&1 and lat<6:reg[lat]=reg[lat]&15|(b&63)<<4
        fr[f]=reg[:]
    F=sorted(fr);best=(0,0);last=F[-1]
    for off in range(F[0]-2,F[0]+90):
        q=[(off+s*st+3,m) for s,m in R if off+s*st+3<=last]
        ok=sum(1 for f,m in q if f in fr and abs(fr[f][0]-per(m))<=1 and fr[f][1]<15)
        if ok>best[0]:best=(ok,len(q),off)
    t2=fr[F[len(F)//2]]
    print(f'{name:9s} lead notes on time and in tune: {best[0]}/{best[1]}')
