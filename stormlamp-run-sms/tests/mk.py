"""writes the playtest scripts. A run = route choices + how to answer each cue."""
B={1:'left',2:'right',3:'down',4:'2',5:'1'}
M=[l.split() for l in open('gen/meta.txt')]
ST=[(int(w[2]),int(w[3])) for w in M if w[0]=='stage'];EV=[list(map(int,w[1:])) for w in M if w[0]=='event'];FK=[list(map(int,w[1:])) for w in M if w[0]=='fork']
WR=[list(map(int,w[1:])) for w in M if w[0]=='wreck']
FI={w[1]:(int(w[2]),int(w[3])) for w in M if w[0]=='film'}
def answer(e,d=3,mode=0,alt=False,check=True):
    k,a,b,op,dead=e[:5];late={0:7,4:7,1:6}.get(k,0) if mode==1 else 0;o=[f'waituntil pos >= {op+late+(1 if late else d)} 4000']
    if k==0:o+=[f'tap {B[a]}']
    if k==1:o+=[f'tap {B[a]}','run 9',f'tap {B[b]}']
    if k==2:o+=[f'hold {B[a]}',f'waituntil answered == 1 200','hold none']
    if k==3:
        for _ in range(11 if mode==1 else 8):o+=[f'tap {B[a]}','run 5']
    if k==4:o+=[f'tap {B[b if alt else a]}']
    return o+['run 6']+(['expect answered == 1 w1'] if check else [])
def start(mode=0,first=True):
    o=['symbols gen/game.noi','run 90','expectvdp display 1','waituntil pos == 29 600','expectcolors 6']
    if mode:o+=['tap down','run 8']+['tap right','run 8']*mode+['tap up','run 8']
    return o+['screenshot shots/t_title.ppm','tap 1','waituntil state == 1 60 w1','run 80','tap 1','waituntil state == 2 100 w1',f'expect mode == {mode} w1']
def chapter(i,mode=0,alt=False,skip=(),d=3,shots=False):
    o=[f'waituntil stage == {i} 900 w1',f'waituntil state == 2 300 w1','run 12']
    for j,e in enumerate(EV[i*6:i*6+6]):
        if j in skip:o+=[f'waituntil pos >= {WR[i][0 if not e[11] else 1]+4} 4000']+([f'screenshot shots/crash{i}_{j}.ppm'] if shots else [])+[f'waituntil pos <= {e[7]+12} 1200']
        if shots:o+=[f'waituntil pos >= {e[7]+18} 4000',f'screenshot shots/s{i}_{j}t.ppm',f'waituntil pos >= {e[3]+2} 900',f'screenshot shots/s{i}_{j}c.ppm']
        o+=answer(e,d,mode,alt)
    return o+['waituntil state == 4 2000 w1','run 60']+(['screenshot shots/t_clear.ppm'] if i==0 else [])+['run 60','tap 1']
def fork(n,r):return ['waituntil state == 7 600 w1','run 60',f'screenshot shots/t_fork{n}.ppm',f'tap {"right" if r else "left"}','run 4',f'expect route == {r} w1']
def run(mode,r0,r1,alt=False,skip={},d=3,shots=False,end=1):
    o=start(mode)+chapter(0,mode,alt,skip.get(0,()),d,shots)+fork(0,r0)+chapter(2 if r0 else 1,mode,alt,skip.get(1,()),d,shots)
    o+=[f'waituntil state == 1 900 w1','run 90','screenshot shots/t_quiet.ppm','tap 1']+fork(1,r1)+chapter(4 if r1 else 3,mode,alt,skip.get(2,()),d,shots)
    o+=chapter(5,mode,alt,skip.get(3,()),d,shots)+chapter(6,mode,alt,skip.get(4,()),d,shots)
    o+=['waituntil state == 6 400 w1','print lens w1','run 12',f'waituntil pos >= {FI["ENDA" if end==1 else "ENDB"][0]+120} 1500',f'screenshot shots/t_end{end}.ppm',f'waituntil pos >= {FI["ENDA" if end==1 else "ENDB"][1]} 3000',f'waituntil won == {end} 300 w1','run 60','tap 1','run 40','tap 1','run 60','screenshot shots/t_final.ppm','tap 1','waituntil state == 8 600 w1','run 20','tap up','run 20','tap right','run 20','tap down','run 20','tap right','run 20','screenshot shots/t_sign.ppm','tap 1','run 30','screenshot shots/t_table.ppm','tap 1','waituntil state == 0 900 w1','print score','print over w1','spmin','expectpace 0']
    # what was saved must survive a reset
    return o+['reset','run 200','waituntil state == 0 60 w1','screenshot shots/t_saved.ppm']
def w(n,o):open(f'tests/{n}.txt','w').write('\n'.join(o)+'\n')
w('west',run(0,0,0,shots=True));w('east',run(0,1,1,alt=True,skip={1:(1,)},shots=True))
w('hard',run(1,0,1));w('nocues',run(2,1,0,d=2))
w('broken',run(0,1,0,skip={0:(0,2),1:(1,),4:(4,)},end=2))
e=EV[0]
w('fail',start()+[f'waituntil pos >= {e[3]+3} 2500','tap right','run 6','expect answered == 2 w1','waituntil lives == 3 900 w1','expect lens == 6 w1',f'waituntil pos <= {e[7]+12} 300','waituntil lives == 1 3000 w1','waituntil state == 3 1500 w1','run 100','tap 1','waituntil state == 2 60 w1','expect lives == 3 w1','expect conts == 2 w1','run 60','pause','waituntil state == 5 30 w1','run 30','pause','waituntil state == 2 30 w1','waituntil state == 3 6000 w1','waituntil state == 0 3000 w1','run 40',
 'tap down','run 8','tap down','run 8','tap 1','run 30','screenshot shots/t_chapters.ppm','tap 1','waituntil state == 2 100 w1','expect practice == 1 w1','reset','run 60','waituntil demo == 1 3000 w1','waituntil cur == 5 5000 w1','expect misses == 0 w1','tap 1','waituntil state == 0 120 w1','waituntil demo == 1 3000 w1','waituntil cur == 5 5000 w1','expect misses == 0 w1','expect stage == 3 w1'])
h=EV[4]
w('hold',start()+sum((answer(x) for x in EV[:4]),[])+[f'waituntil pos >= {h[3]+3} 3000','print pos','hold down','run 20','print step w1','print answered w1','hold none','run 10','print step w1','print answered w1','print mode w1','expect answered == 2 w1'])
