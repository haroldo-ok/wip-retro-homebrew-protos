import sys,os,re;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from rom import run
core='/home/claude/dl/picodrive/picodrive_libretro.so'
def vals(o,k):return [int(x) for x in re.findall(r'(?:^|\n)%s = (-?\d+)'%re.escape(k),o)]
def ok(n,c,x=''):print('PASS' if c else 'FAIL',n,x)
P="press %s 5\nrun 14\n"
def menu(*k):return "run 60\n"+''.join(P%x for x in k)
# survival by real buttons, hands off: must end by itself and record a distance
c,o=run(core,menu('start','up','start','start','start')+"until $scene 4 90\nuntil $scene 5 12000\nrun 40\nshot m0\npeek $dist\npeek $survbest\nsavewrite s1.srm\npress start 5\nrun 30\npeek $scene\n")
ok('survival ends and records distance',c==0 and vals(o,'dist')==vals(o,'survbest') and vals(o,'dist')[0]>50,(c,vals(o,'dist'),vals(o,'scene')))
d=vals(o,'survbest')[0]
c,o=run(core,"saveload s1.srm\nrun 60\npeek $survbest\n");ok('record survives power-off',vals(o,'survbest')==[d],vals(o,'survbest'))
# long survival flight unlocks the Comet
c,o=run(core,menu('start','up','start','start','start')+"until $scene 4 90\npoke $demo 2\nuntil $dist 1600 12000\nshot m1\npoke $hull 1\npoke $demo 0\nuntil $scene 5 9000\nrun 40\npeek $unlock\nsavewrite s2.srm\npress start 5\nrun 30\npeek $scene\nshot m2\n")
ok('15 km unlocks the Comet',c==0 and vals(o,'unlock')==[2] and vals(o,'scene')==[8],(c,vals(o,'unlock'),vals(o,'scene')))
c,o=run(core,"saveload s2.srm\nrun 60\npeek $unlock\n"+''.join(P%x for x in('start','start','left','left'))+"peek $craft\npress start 5\nrun 14\npeek $scene\nshot m3\n")
ok('unlock survives power-off, craft selectable',vals(o,'unlock')==[2] and vals(o,'craft')==[4] and vals(o,'scene')==[7],(vals(o,'unlock'),vals(o,'craft'),vals(o,'scene')))
c,o=run(core,menu('start','start','left','start')+"peek $craft\npeek $scene\n");ok('locked craft refused',vals(o,'craft')==[5] and vals(o,'scene')==[2])
c,o=run(core,menu('start','start','start','down','start')+"peek $cupid\npeek $scene\n");ok('locked cup refused',vals(o,'cupid')==[1] and vals(o,'scene')==[7])
# time trial with ghost
c,o=run(core,menu('start','down','down','start','start','left','left','start')+"until $scene 4 90\npeek $track\npoke $demo 2\nuntil $lap 3 4000\nrun 60\nshot m4\npeek $delta\nuntil $scene 5 4000\nrun 10\npeek $best+16\n")
ok('time trial, ghost and delta on course 5',c==0 and vals(o,'track')==[4] and vals(o,'delta')[0]!=0 and 300<int(re.findall(r'= (\d+)',o)[-1])<1200,(vals(o,'delta'),))
# a save made by the first edition: 'VG1', laps 700 650 705 (68000 byte layout)
v=[700,650,705];b=bytearray(512);raw={0:86,2:71,4:49};s=0x5A
for i,x in enumerate(v):h,l=x>>8,x&255;raw[6+i*4]=h;raw[8+i*4]=l;s+=(h^((l<<1)&0x1FF)^i)
raw[18]=s&255
one=open('tests/out/s1.srm','rb').read();k=1 if one[1]==0x56 or one[0]!=0x56 else 0
b=bytearray(len(one))
for a,x in raw.items():
    if a+k<len(b):b[a+k]=x
open('tests/out/old.srm','wb').write(b)
c,o=run(core,"saveload old.srm\nrun 60\npeek $best\npeek $best+4\npeek $best+8\n");r=[int(x) for x in re.findall(r'= (\d+)',o)][-3:];ok('first-edition save converted',r==v,(r,one[:12].hex()))
# full Frontier Cup and Grand Tour
for cup,n,u in((1,3,29),(2,6,25)):
    s="run 60\npoke $unlock 25\n"+''.join(P%x for x in('start','start','start'))+(P%'down')*cup+P%'start'
    for r in range(n):s+="press start 5\nuntil $scene 4 90\npoke $demo 2\nuntil $scene 5 9000\nrun 30\npoke $demo 0\npress start 5\nuntil $scene 6 60\nrun 30\npress start 5\nrun 30\n"
    c,o=run(core,s+"peek $scene\npeek $unlock\nshot m%d\n"%(4+cup));ok(('','Frontier Cup','Grand Tour')[cup]+' completes',c==0 and vals(o,'unlock')==[u],(c,vals(o,'scene'),vals(o,'unlock')))
