import sys,os;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from rom import run,sym
core='/home/claude/dl/picodrive/picodrive_libretro.so'
s="run 40\npress start 4\nrun 10\npress down 4\nrun 10\npress start 4\nrun 10\npress start 4\nrun 10\npress right 4\nrun 20\n"+''.join('peek %08x\n'%(sym[n]+i*4) for n,c in(('_cam',8),('_vb',24)) for i in range(c))
v=[int(l.split('=')[1])&0xffffffff for l in run(core,s)[1].splitlines() if '=' in l and 'ratio' not in l]
print('cam',[x-(x>>31<<32) for x in v[:3]],[hex(x) for x in v[3:8]]);
for i in range(0,24,4):print([x-(x>>31<<32) for x in v[8+i:11+i]],hex(v[11+i]))
r=open('build/vg.raw','rb').read();a=sym['_c1_seg']-0x2000000;print(r[a:a+24].hex());a=sym['_c1_vert']-0x2000000;print(r[a:a+24].hex())
