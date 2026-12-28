"""Reads game variables out of RAM dumps and checks that the game really advanced."""
import sys,glob,re
sy={x.split()[2]:int(x.split()[0],16)&0xFFFF for x in open(sys.argv[1]) if len(x.split())>2};pre,mode=sys.argv[2:4];R=[]
for f in sorted(int(re.findall(r'(\d+)\.ram',x)[0]) for x in glob.glob(pre+'*.ram')):
    d=bytearray(open(f'{pre}{f}.ram','rb').read());d[0::2],d[1::2]=d[1::2],d[0::2]
    v={k:int.from_bytes(d[sy[k]:sy[k]+b],'big') for k,b in(('state',1),('level',1),('left_',1),('bossphase',1),('score',4),('missiles',1),('px',2),('py',2),('hd',2),('shots_fired',2),('tick',2),('dbg_frames',2))};v['f']=f;R.append(v)
if mode=='pad':
    a,b,c,e=R;assert b['px']!=a['px'] or b['py']!=a['py'],'did not drive';assert b['hd']!=a['hd'],'did not turn';assert b['shots_fired']>a['shots_fired'],'did not fire'
    assert c['tick']-b['tick']<25,'pause did not stop the game';assert e['tick']>c['tick']+100,'pause did not end';print('pad test: drive, turn, fire, pause, resume OK')
else:
    fps=[((q['dbg_frames']-p['dbg_frames'])&65535)/(q['f']-p['f'])*59.92 for p,q in zip(R,R[1:]) if p['level']==q['level']]
    for v in R: print(v['f'],'sector',v['level']+1,'state',v['state'],'left',v['left_'],'boss',v['bossphase'],'score',v['score'])
    assert any(v['state']==4 for v in R),'ending not reached';print('campaign: ending reached; frame rate inside sectors min %.1f mean %.1f'%(min(fps),sum(fps)/len(fps)))
