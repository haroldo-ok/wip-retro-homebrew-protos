cp src/game.c /tmp/game.bak; python3 - <<'P'
s=open('src/game.c').read()
s=s.replace("    PROF(6) f++;","    PROF(6){static u16 l0;u16 t_=prof_now(),w=t_-l0;extern u16 hist[2][32];hist[ticked][(w>>4)>31?31:w>>4]++;f++;frame_end();l0=prof_now();goto done_;}done_:;if(0){f++;").replace("frame_end();PROF(0)}","frame_end();}PROF(0)}")
s=s.replace("static s16 iabs(","u16 hist[2][32];static s16 iabs(",1)
open('src/game.c','w').write(s)
P
export PATH=/opt/bin:$PATH GDK=/opt/sgdk; make clean >/dev/null; make EXTRA_FLAGS="-DPROFILE -DAUTOSTAGE=5 -DAUTOTOUR" 2>&1 | sed 's/\x1b\[[0-9;]*[mK]//g'| grep -E "rror";sh tests/run.sh p 2050 "ram@440,ram@2000" >/dev/null; cp /tmp/game.bak src/game.c; python3 - <<'P'
import sys;sys.path.insert(0,'tests');from ram import *
S=syms();n=1560-(rd('shots/p_2000.ram','missed',2)-rd('shots/p_440.ram','missed',2));print('frames',n,'of 1560')
for i,q in enumerate(('wait','input+sim','road','sprites','hud','sound','misc')):print(q,'%.1f'%((rd('shots/p_2000.ram',S['prof_t']+i*4,4)-rd('shots/p_440.ram',S['prof_t']+i*4,4))/n),end='  ')
print()
for k in(0,1):print('sim' if k else 'far',[rd('shots/p_2000.ram',S['hist']+k*64+i*2,2) for i in range(32)])
P
