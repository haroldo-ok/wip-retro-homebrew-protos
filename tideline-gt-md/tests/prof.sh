sh tests/run.sh p 1700 "200-204:start,260-264:b,320-324:b,380-384:b,440-1700:b,ram@800,ram@1600" >/dev/null
python3 - <<'P'
import sys;sys.path.insert(0,'tests');from ram import *
a,b='shots/p_800.ram','shots/p_1600.ram';S=syms();n=800-(rd(b,'missed',2)-rd(a,'missed',2));print('frames shown per 800 blanks',n)
for i,q in enumerate(('blank wait','input+sim','road','sprites','hud','sound','misc','cal','rsetup','rloop','rsky','rrows')):print(q,'%.1f lines'%((rd(b,S['prof_t']+i*4,4)-rd(a,S['prof_t']+i*4,4))/n))
P
