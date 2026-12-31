"""Whole-game emulator playthrough: solver routes for the stages, auto-player for the bosses."""
N={4:'left',8:'right',2:'down',32:'2',16:'1'}
h=lambda a:'hold '+('+'.join(v for k,v in N.items() if a&k) or 'none')
o=['symbols game.noi','run 200','expectvdp display 1','screenshot shots/p_title.ppm','tap 1','run 60','screenshot shots/p_story.ppm']
def until(st): 
    o.append(f'pressuntil state == {st} 1 80 25')
def stage(s,lastq):
    r=[int(x) for x in open(f'tests/route{s}.txt')]
    until(1); o.extend(['run 20',f'expect stage == {s} w1',f'screenshot shots/p_card{s}.ppm','tap 1','run 3',h(r[0]),'waituntil state == 2 300 w1','poke god 1 w1','poke can_airdash 0 w1','poke mini_done 1 w1','poke zt 0 w1','poke lives 3 w1'])
    prev=r[0]
    for i,a in enumerate(r):
        if i and a!=prev: o.extend([f'waituntil sframe >= {i*4} 200',h(a)]); prev=a
        if i==len(r)*2//5: o.append(f'screenshot shots/s{s}_a.ppm')
        if i==len(r)*7//10: o.append(f'screenshot shots/s{s}_b.ppm')
    o.extend([f'waituntil sframe >= {len(r)*4} 200','hold right','waituntil boss_on == 1 200 w1','hold none','print sframe','poke god 2 w1','poke autow 1 w1','poke bhits 0 w1','waituntil boss_st == 1 300 w1','run 170',f'screenshot shots/b{s}.ppm'])
    if s==12: o.extend(['waituntil boss_k == 17 9000 w1','expect boss_q == 2 w1','waituntil boss_st == 1 300 w1','run 60','screenshot shots/heart1.ppm','run 160','screenshot shots/heart2.ppm','run 200','screenshot shots/heart3.ppm'])
    for q in range(lastq): o.append(f'waituntil boss_q == {q+1} 7000 w1')
    o.extend(['waituntil win_t > 0 7000 w1',f'echo STAGE {s}','print bhits w1','print sframe','poke autow 0 w1','waituntil state != 2 500 w1','run 40'])
stage(8,0); until(6)
for i in range(8):
    o.extend(['run 30',f'screenshot shots/p_map{i}.ppm',f'poke sel {i} w1','run 10','tap 1','run 30']); stage(i,0); o.append(f'screenshot shots/p_get{i}.ppm')
    if i<7: until(6)
o.append('expect done == 255 w1')
for i,s in enumerate((9,10,11,12)): stage(s,{11:3}.get(s,0))
o+=['expect spire == 3 w1','expect state == 4 w1','run 150','screenshot shots/p_end.ppm']+['tap 1','run 50']*12+['run 100','screenshot shots/p_end2.ppm','spmin']
open('tests/full.txt','w').write('\n'.join(o)+'\n')

# second script: every mini-boss and set piece, reached by moving Pim there
import sys; sys.path.insert(0,'tools'); import levels
o=['symbols game.noi','run 200','tap 1','run 20','pressuntil state == 1 1 80 25','run 20','tap 1','waituntil state == 2 300 w1','poke god 1 w1','poke boss_on 1 w1','poke win_t 200 w1','waituntil state != 2 300 w1','pressuntil state == 6 1 80 25']
for s in range(8):
    L=levels.LEVELS[s]; col=lambda ch:[c for c in range(len(L[0])) if any(r[c]==ch for r in L)]
    M=col('M')[0]; Z=col('Z')[0]; P=col('P')[0]; Br=col('B')[0]
    o+=['run 30',f'poke sel {s} w1','run 5','tap 1','run 40','pressuntil state == 2 1 80 25',f'expect stage == {s} w1','poke god 1 w1','poke mini_done 1 w1']
    o+=[f'poke px {(Z*16+20)*16}','poke py 2304','run 460','expect zone_t > 0']+[x for i in range(3) for x in ('run 47',f'screenshot shots/z{s}_{i}.ppm')]
    o+=[f'poke px {(M*16+50)*16}','poke py 2304','poke cam_min 0','poke mini_done 0 w1','waituntil boss_on == 1 600 w1','poke god 2 w1','poke bhits 0 w1','waituntil boss_st == 1 300 w1','run 60',f'screenshot shots/m{s}.ppm','waituntil boss_on == 0 5000 w1',f'echo MINI {s}','print bhits w1','expect mini_done == 1 w1']
    o+=['poke god 1 w1','poke boss_on 1 w1','poke win_t 200 w1','waituntil state != 2 300 w1','run 40']+(['pressuntil state == 6 1 80 25'] if s<7 else ['tap 1','waituntil state == 7 400 w1'])
o+=['spmin']
open('tests/pieces.txt','w').write('\n'.join(o[:-1])+'\nspmin\n')
