import sys;sys.path.insert(0,'tests')
import numpy as np;from rom import run
core='/home/claude/dl/picodrive/picodrive_libretro.so'
for t in(0,4,5):
    c,o=run(core,f"run 60\npoke $mode 1\npoke $track {t}\npoke $scene 3\nrun 4\npress start 6\nuntil $scene 4 90\npoke $demo 2\nuntil $t 112 400\naudio cl\nrun 2400\naudio off\n")
    x=np.fromfile('tests/out/cl.raw',np.int16);print('track',t+1,'race mix peak',abs(x.astype(int)).max(),'samples at the limit',(abs(x.astype(int))>=32700).sum(),'of',len(x))
