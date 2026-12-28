import sys,os,subprocess;sys.path[:0]=['tests']
import numpy as np;from rom import run,sym,off
import importlib.util as u
sp=u.spec_from_file_location('sng','tools/songs.py');sys.path.insert(0,'tools');m=u.module_from_spec(sp);sp.loader.exec_module(m)
core='/home/claude/dl/picodrive/picodrive_libretro.so';a=sym['_G']+off['music']-1
N=['Title','Cinder Trench','Tidal Works','Storm Spire','Glacier Pass','Ember Foundry','Crown Citadel'];out=[];t=0;ch=';FFMETADATA1\ntitle=Volta Gorge 32X soundtrack\n'
for i,f in enumerate(m.ALL):
    s=f();s.render();L=s.starts[-1]
    run(core,"run 60\npress start 4\nrun 20\npoke %08x 0\nrun 10\naudio lp\npoke %08x %d\nrun %d\naudio off\n"%(a,a,(i+1)<<16,int((L+4)*60)))
    x=np.fromfile('tests/out/lp.raw',np.int16).reshape(-1,2).astype(np.float32);n=4*44100;x[-n:]*=np.linspace(1,0,n)[:,None]**1.5
    x=np.vstack([x,np.zeros((44100,2),np.float32)]);out.append(x);d=len(x)/44100;print('%d:%02d %s'%(t//60,t%60,N[i]));ch+='[CHAPTER]\nTIMEBASE=1/1000\nSTART=%d\nEND=%d\ntitle=%s\n'%(t*1000,(t+d)*1000,N[i]);t+=d
np.vstack(out).astype(np.int16).tofile('tests/out/ost.raw');open('tests/out/ost.txt','w').write(ch)
subprocess.check_call(['ffmpeg','-v','error','-y','-f','s16le','-ar','44100','-ac','2','-i','tests/out/ost.raw','-i','tests/out/ost.txt','-map_metadata','1','-c:a','libmp3lame','-b:a','192k','/home/claude/volta_gorge_32x_soundtrack.mp3'])
