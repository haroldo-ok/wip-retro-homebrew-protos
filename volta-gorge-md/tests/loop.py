"""Plays each song for two full passes: the second must match the first (nothing left hanging, no drift); checks tuning too."""
import sys,os;sys.path[:0]=['tests','tools']
import numpy as np;from rom import run,sym,off
import importlib.util as u
sp=u.spec_from_file_location('sng','tools/songs.py');m=u.module_from_spec(sp);sp.loader.exec_module(m)
core='/home/claude/dl/picodrive/picodrive_libretro.so';a=sym['_G']+off['music']-1
def spec(x):
    n=len(x)//2940;x=x[:n*2940].reshape(n,2940)*np.hanning(2940);F=np.abs(np.fft.rfft(x))[:,2:400];return np.log1p(F.reshape(n,-1)/2000)
for i,f in enumerate(m.ALL):
    s=f();s.render();L=int(round(s.starts[-1]*60))
    c,o=run(core,"run 60\npress start 4\nrun 20\npoke %08x 0\nrun 10\npoke %08x %d\naudio lp\nrun %d\naudio off\n"%(a,a,(i+1)<<16,L*2+30))
    x=np.fromfile('tests/out/lp.raw',np.int16).reshape(-1,2).astype(float);k=L*735;A=spec(x[2940*2:k].mean(1));B=spec(x[k+2940*2:2*k].mean(1));n=min(len(A),len(B));A,B=A[:n],B[:n]
    r=(A*B).sum()/np.sqrt((A*A).sum()*(B*B).sum());y=x[:k].mean(1);F=np.abs(np.fft.rfft(y*np.hanning(len(y))));fr=np.fft.rfftfreq(len(y),1/44100)
    e=[]
    for q in range(48,96):
        h=440*2**((q-69)/12);w=(fr>h*.985)&(fr<h*1.015);e.append((F[w].max(),1200*np.log2(fr[w][F[w].argmax()]/h)))
    e.sort(reverse=True);print('%-8s exit %d loop %.1fs  pass 2 matches pass 1: %.4f  tuning of 10 strongest notes: median %.1f cents, worst %.1f  peak %d'%(f.__name__,c,L/60,r,np.median([abs(t) for _,t in e[:10]]),max(abs(t) for _,t in e[:10]),abs(x).max()))
