import sys
off=int(sys.argv[1]);btn=sys.argv[2];N=['up','down','left','right','1','2']
o=['symbols build/game.noi','run 90',f'tap {btn}']
for n in range(16):
    d=open(f'build/bot{n:02d}.bin','rb').read()
    o+=['hold none','waituntil mode == 0 400 w1','waituntil mode == 1 400 w1',f'expect lv == {n} w1']
    if off:o.append(f'run {off}')
    i=0;t=0;shot=len(d)//2
    while i<len(d):
        j=i
        while j<len(d) and d[j]==d[i] and j-i<200 and not(i<shot<=j and j>i): j+=1
        h='+'.join(N[k] for k in range(6) if d[i]>>k&1) or 'none'
        o+=[f'hold {h}',f'run {j-i}'];
        if i<shot<=j:o.append(f'screenshot shots/r{n:02d}.ppm');shot=10**9
        i=j
    o+=['waituntil cleared == 1 4 w1','expect coils_left == 0','print timer w1']
o+=['hold none','waituntil state == 3 600 w1','run 60','screenshot shots/end.ppm','expectpace 0','spmin']
print('\n'.join(o))
