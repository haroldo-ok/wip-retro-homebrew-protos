# Whole campaign on one save, normal exits forced on the first pass; checks timing, saves, tick rate
from bot2 import *
e=Emu();e.f(0,60);e.L.bad_writes();e.to_map();tot=0
for l in range(len(STG)):
    assert e.b('sv',2)==l,(l,e.b('sv',2),e.b('sv',1))
    e.set('sv',l,2);e.f(0,40);e.tap(B1);e.until(2,1)
    t0,n0=e.b('tick'),e.n;tk=[0,t0]
    def hook(q): d=(q.b('tick')-tk[1])&255;tk[0]+=d;tk[1]=q.b('tick')
    r=play(e,l,log=lambda *a:None,hook=hook);fr=e.n-n0
    print(l,r,'got %d'%e.b('got'),'ticks/s %.1f'%(tk[0]*59.92/fr),'maxlag',e.b('maxlag'),'late writes',e.L.bad_writes(),flush=True)
    if r[0]!='clear': break
    e.f(0,400);e.tap(B1);e.until(6 if l==len(STG)-1 else 7,1)
e.f(0,60);e.tap(B1);e.until(7);med=[e.b('sv',3+i) for i in range(len(STG))];print('medals',med,'unlocked',e.b('sv',1))
e2=Emu(keep=True);e2.to_map();print('after power cycle',[e2.b('sv',3+i) for i in range(len(STG))]==med,'unlocked',e2.b('sv',1));e2.f(0,30);e2.img().save('shots/map.png')
