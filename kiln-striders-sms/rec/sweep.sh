#!/bin/sh
# sweep.sh "picks" "seeds" mode
cd /root/ks; python3 rec/patch.py; gcc -O3 -march=native -w -o rec/bot2 rec/bot2.c rec/z80.c -lm || exit 1
for p in $1; do for s in $2; do echo "$s $p $3"; done; done | timeout 500 xargs -P2 -L1 sh -c './rec/bot2 kilnstriders.sms $0 $1 $2 2>&1 | tail -1' | sort > /tmp/res
python3 - <<'P'
import re,collections
L=[l for l in open('/tmp/res') if l.startswith('END')];g=collections.defaultdict(list)
for l in L:
    d=dict(re.findall(r'(pick|gm|stage|wins|score) ?(\d+)',l));a,b=re.search(r'late (\d+)/(\d+)',l).groups();g[d['pick']].append((int(d['gm']),int(d['stage']),int(d['wins']),int(a)/int(b)))
for k,v in sorted(g.items()):print('pick',k,'cleared',sum(x[0]==5 for x in v),'of',len(v),'reached',sorted(x[1] for x in v),'wins',[x[2] for x in v],'late %.0f%%'%(100*sum(x[3] for x in v)/len(v)))
P
