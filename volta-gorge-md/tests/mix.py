"""Balance report: A-weighted level of every part per section, from solo recordings of the real ROM."""
import sys,os,subprocess;sys.path[:0]=[os.path.dirname(os.path.abspath(__file__)),'tools']
import numpy as np
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import songs
core='/home/claude/dl/picodrive/picodrive_libretro.so';PARTS=['lead','harm','bass','comp','psg','drums']
SEC=[]
for f in songs.ALL:s=f();s.render();SEC.append(s.starts)
def aw(x):
    F=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/44100);f2=f*f;A=1.26*(12194**2*f2*f2)/((f2+20.6**2)*np.sqrt((f2+107.7**2)*(f2+737.9**2))*(f2+12194**2)+1e-9);return np.fft.irfft(F*A,len(x))
lev={}
for p in PARTS:
    subprocess.run('touch tools/songs.py;SOLO=%s make -s >/dev/null 2>&1'%p,shell=True)
    code='''import sys;sys.path.insert(0,"tests")
from rom import run,sym,off
a=sym["_G"]+off["music"]-1
for i,sec in enumerate(%r):
    run(%r,"run 60\\npress start 4\\nrun 20\\npoke %%08x 0\\nrun 10\\naudio st%%d\\npoke %%08x %%d\\nrun %%d\\naudio off\\n"%%(a,i,a,(i+1)<<16,int(sec*60)))
'''%([s[-1] for s in SEC],core)
    subprocess.check_call([sys.executable,'-c',code])
    for i,s in enumerate(SEC):
        x=aw(np.fromfile('tests/out/st%d.raw'%i,np.int16).reshape(-1,2).astype(np.float32).mean(1))
        for k in range(len(s)-1):
            y=x[int(s[k]*44100):int(s[k+1]*44100)];y=y[:len(y)//4410*4410].reshape(-1,4410).std(1);y=y[y>12];lev[i,k,p]=20*np.log10(np.sqrt((y**2).mean())) if len(y)>4 else 0
subprocess.run('touch tools/songs.py;make -s >/dev/null 2>&1',shell=True)
print('dB(A), lead margin = lead minus loudest pitched part')
for i,f in enumerate(songs.ALL):
    for k in range(len(SEC[i])-1):
        r=[lev[i,k,p] for p in PARTS];back=max(r[2:5]);print('%-8s %d '%(f.__name__,k)+' '.join('%s %4.0f'%(p,v) for p,v in zip(PARTS,r))+('   margin %+.0f'%(r[0]-back) if r[0]>10 else ''))
