"""Record every song from the ROM (menu scene, no effects) and measure it. songs.py [seconds] [prefix]"""
import sys,os,re;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np;from rom import run,sym,off
core='/home/claude/dl/picodrive/picodrive_libretro.so'
sec=int(sys.argv[1]) if len(sys.argv)>1 else 40;pre=sys.argv[2] if len(sys.argv)>2 else 'song'
N=['Title','Cinder','Tidal','Storm','Glacier','Foundry','Crown']
for i in range(7):
    a=sym['_G']+off['music']-1 # the 32-bit word holding sfx,music
    s="run 60\npress start 4\nrun 20\npoke %08x 0\nrun 10\naudio %s%d\npoke %08x %d\nrun %d\naudio off\n"%(a,pre,i,a,(i+1)<<16,sec*60)
    c,o=run(core,s);x=np.fromfile('tests/out/%s%d.raw'%(pre,i),np.int16).reshape(-1,2).astype(np.float32);m=x.mean(1)
    F=np.abs(np.fft.rfft(m[:44100*sec]))**2;f=np.fft.rfftfreq(min(len(m),44100*sec),1/44100);T=F[f>30].sum()
    band=[100*F[(f>=l)&(f<h)].sum()/T for l,h in((30,150),(150,500),(500,2000),(2000,6000),(6000,20000))]
    w=m[:len(m)//22050*22050].reshape(-1,22050).std(1);side=(x[:,0]-x[:,1]).std()/max(1,(x[:,0]+x[:,1]).std())
    print('%-8s exit %d rms %5d peak %5d  half-second level spread %4.1f dB  width %.2f  bands low..high %s'%(N[i],c,m.std(),abs(x).max(),20*np.log10(np.percentile(w,95)/max(1,np.percentile(w,5))),side,' '.join('%2.0f%%'%b for b in band)))
