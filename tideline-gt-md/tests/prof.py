# per-function 68000 cycles, from the profiling core.  usage: prof.py [frames]
import bisect,sys
S=[]
for l in open('out/release/symbol.txt'):
    p=l.split()
    if len(p)>2 and p[1] in 'tTdD':S.append((int(p[0],16),p[2]))
S.sort();K=[a for a,_ in S];d={};tot=0
for l in open('/tmp/prof.txt'):
    a,c=l.split();a=int(a,16);c=int(c)/7;i=bisect.bisect_right(K,a)-1;d[S[i][1]]=d.get(S[i][1],0)+c;tot+=c
n=float(sys.argv[1]) if len(sys.argv)>1 else 1
for k,v in sorted(d.items(),key=lambda t:-t[1])[:22]:print('%-32s %5.1f%% %8.0f cycles/blank'%(k.split('.')[0],100*v/tot,v/n))
