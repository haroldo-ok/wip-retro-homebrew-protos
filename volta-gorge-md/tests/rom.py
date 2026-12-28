#!/usr/bin/env python3
"""rom.py CORE.so SCRIPT - run a harness script; $field = address of G.field, @sym = address of a global"""
import subprocess,re,sys,os
B='/opt/toolchains/sega/sh-elf/bin/sh-elf-';os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.makedirs('build',exist_ok=True);os.makedirs('tests/out',exist_ok=True)
sym={l.split()[2]:int(l.split()[0],16) for l in subprocess.check_output([B+'nm','build/vg.elf'],text=True).splitlines() if len(l.split())==3}
subprocess.check_call([B+'gcc','-m2','-mb','-S','-O1','-fno-common','tests/offs.c','-o','build/offs.s'])
off={m[1]:int(m[2]) for m in re.finditer(r'_o_(\w+):\n\s+\.long\s+(\d+)',open('build/offs.s').read())}
off['scene']=0
def run(core,text,name='x'):
    t=re.sub(r'\$(\w+)(?:\+(\d+))?',lambda m:'%08x'%(sym['_G']+off[m[1]]+int(m[2] or 0)),text);t=re.sub(r'@(\w+)',lambda m:'%08x'%sym['_'+m[1]],t)
    open('build/s.txt','w').write(t);r=subprocess.run(['tests/harness',core,'rom/volta_gorge.32x','build/s.txt','tests/out'],capture_output=True,text=True)
    rev={sym['_G']+v:k for k,v in off.items()};rev[sym['_stat_frames']]='frames';rev[sym['_stat_ticks']]='ticks'
    return r.returncode,re.sub(r'\b06[0-9a-f]{6}\b',lambda m:rev.get(int(m[0],16),m[0]),r.stdout+r.stderr)
if __name__=='__main__':c,o=run(sys.argv[1],open(sys.argv[2]).read());print('exit',c);print(o)
