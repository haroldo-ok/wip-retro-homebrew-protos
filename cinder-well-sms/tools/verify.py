"""Plays every clip in the real ROM (gallery build) and compares the VRAM picture with the source footage."""
import re,subprocess,os,sys,numpy as np
sys.path.insert(0,'tools');from config import *
names=list(SETS);order=['idle','appear','attack','strike','flare','guard','charge','die','act','act2','attack2','crit','finish','left','mid','right']
steps=[]
fr=lambda s,c,k:np.fromfile(f'build/frames/{s}_{c}.idx',np.uint8).reshape(-1,112,256)[k]
for s in names:
    jun=s.startswith('jun');main='idle' if 'idle' in SETS[s] else list(SETS[s])[0]
    for c in order:
        if c in SETS[s]:
            rn,n,h,kind,ev=SETS[s][c];steps.append((s,c,'clip',(c,0) if (kind=='loop') else (c,n-1) if kind=='end' else (main,0)))
    if jun:
        for c in('left','mid','right'):
            for k in range(4):
                for t in('left','mid','right'):steps.append((s,f'{c}{k}->{t}','exit',(t,0)))
    elif not s.startswith(('walk','stairs','relic','title','victory','dawn')) and 'idle' in SETS[s]:
        for k in range(SETS[s]['idle'][1]):steps.append((s,f'idle{k}->','exit',('idle',0)))
os.makedirs('build/dump',exist_ok=True)
t='symbols build/gal.noi\n'
for i in range(len(steps)):t+=f'waituntil g_step == {i+1} 1500 w2\nrun 2\ndumpstate build/dump/{i}.bin\npoke g_go 1 w1\n'
t+='waituntil g_step == 65535 600 w2\nexpectpace 0\nspmin\n';open('build/gal.txt','w').write(t)
o=subprocess.run([os.path.expanduser('~/.devkitsms/bin/smstest'),'build/gallery.sms','build/gal.txt'],capture_output=True,text=True).stdout
print('\n'.join(l for l in o.splitlines() if 'FAIL' in l or 'fast VRAM' in l or 'RESULT' in l or 'sp' in l.lower())[:1500])
ALL=np.array([[(c>>(2*k)&3)*85. for k in range(3)] for c in range(64)])
errs=[];bl=lambda a:a.reshape(28,4,64,4,3).mean((1,3))
for i,(s,c,k,(rc,rf)) in enumerate(steps):
    v=np.fromfile(f'build/dump/{i}.bin',np.uint8)[:16384]
    nt=v[0x3800:0x3800+896].view('<u2')&511;pl=v[:0x3800].reshape(448,8,4)
    T=sum(np.unpackbits(pl[:,:,b:b+1],axis=2)<<b for b in range(4))
    im=T[nt].reshape(14,32,8,8).transpose(0,2,1,3).reshape(112,256)
    pal=ALL[list(open(f'build/frames/{s}.pal','rb').read())]
    e=np.sqrt(((bl(pal[im])-bl(pal[fr(s,rc,rf)]))**2).mean());errs.append(e)
    if e>16:print('HIGH',s,c,round(e,1))
print(len(steps),'end states checked; rms colour error mean %.1f max %.1f of 255'%(np.mean(errs),max(errs)))
