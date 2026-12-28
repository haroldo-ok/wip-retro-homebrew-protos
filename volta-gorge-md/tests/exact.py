import sys,os,re,subprocess;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np;from rom import run
core='/home/claude/dl/picodrive/picodrive_libretro.so';bad=0
for t in range(6):
  for k in(60,200,433,777,1250,1901):
    s=f"run 40\npoke $mode 1\npoke $track {t}\npoke $scene 3\nrun 4\npress start 6\nuntil $scene 4 90\npoke $demo 2\nuntil $t 40 200\npoke $rs 1000\npeek $t\nuntil $t {k} 5000\npoke $paused 1\nrun 20\npeek $t\nshot e\n"
    c,o=run(core,s);T=re.findall(r'\bt = (\d+)',o);kk=int(T[-1]);k0=T[0]
    fl=subprocess.run(['build/exact',str(t),str(kk),'build/e.bin',k0],capture_output=True,text=True).stdout.strip()
    h=np.fromfile('build/e.bin','<u2').reshape(224,320);r=np.fromfile('tests/out/e.ppm',np.uint8)[-320*224*3:].reshape(224,320,3).astype(int)
    q=np.stack([(h&31),(h>>5&31),(h>>10&31)],-1);d=(abs(q-np.rint(r*31/255))>1).any(-1).sum();bad+=d>0;print('track',t,'tick',kk,'different pixels',d,'flash',fl)
print('RESULT','FAIL' if bad else 'pixel exact')
