"""Scripted playthrough -> build/trailer.mp4 with synthesised PSG sound"""
import subprocess,os,wave,numpy as np
L=['symbols build/game.noi','run 20','psglog build/vid/psg.txt'];n=0;F=[]
def go(fr):
    global n;c=max(1,fr//3);L.append(f'shots build/vid/s{n:03d}_ {c} 3');F.append((n,c));n+=1
def key(k,fr=40):L.append(f'hold {k}');go(6);L.append('hold none');go(fr)
def poke(a,v):L.append(f'poke {a} {v} w1')
def enter(r,seen=150):poke('force_room',r);key('1',30);go(seen)
def w(sym,val,cap=700):L.append(f'waituntil {sym} == {val} {cap} w1')
def turn(intent,downs,after):
    poke('intent',intent);go(30)
    for _ in range(downs):key('down',9)
    key('1',after)
W=lambda a,v:L.append(f'poke {a} {v} w2')
def fight_(foe_hp):W('ehp',foe_hp);W('emax',foe_hp)
go(120);key('1',110);key('1',12);key('1',120);key('1',50)
key('1',90);key('1',160);key('1',90)                      # who goes down; the Keeper offers help
key('1',150);key('1',70);key('left',50);key('1',290);key('1',10);key('1',90);key('1',10);key('1',40)
key('1',250);key('1',10);key('1',40)                       # lesson: a blow, then the wind-up
key('1',220);key('1',10);key('1',40);key('down',9);key('down',9);key('1',230);key('1',10);key('1',40)
W('ehp',9);key('1',200);key('1',10);key('1',110);key('1',10);key('1',100);key('1',60);key('1',70)
poke('zone',1);poke('ally',1);poke('room_no',2);poke('force_room',13);key('1',300);key('1',10);key('1',130);key('1',10);key('1',90);key('1',70);key('1',60);key('down',9);key('1',90);key('1',60);key('1',70)
poke('ally',2);poke('tam',1);poke('force_room',1);poke('luck',0);key('1',330);key('1',10);key('1',90)
W('hp',60);W('maxhp',60);W('ehp',70);W('emax',70);key('1',260);key('1',330)
L.append('reset');go(200);key('1',60);key('1',40);key('1',150)   # pull the plug mid-fight, and come back to it
W('ehp',1);key('1',190)
open('build/trailer.txt','w').write('\n'.join(L+['psgstop'])+'\n')
o=subprocess.run([os.path.expanduser('~/.devkitsms/bin/smstest'),'cinderwell.sms','build/trailer.txt'],capture_output=True,text=True).stdout;print(o[-200:])
import glob
f=[]
for k,c in F:f+=sorted(glob.glob(f'build/vid/s{k:03d}_*'))[:c]
print(len(f),sum(c for _,c in F),f[:2])
if os.environ.get('LOOK'):raise SystemExit
p=[(int(a),int(b,0) if b.startswith('0x') else int(b,16) if any(x in 'abcdefABCDEF' for x in b) else int(b)) for a,b in (l.split()[:2] for l in open('build/vid/psg.txt') if l.strip())]
print(open('build/vid/psg.txt').read()[:80].replace('\n','|'))
SR=44100;spf=SR/59.92;fr0=20;tot=len(f)*3;out=np.zeros(int(tot*spf)+10,np.float32)
per=[1]*3;vol=[15]*4;nz=4;lat=0;ph=[0.]*3;lf=0x8000;nph=0.;i=0;V=[10**(-v/10) if v<15 else 0 for v in range(16)]
for fr in range(tot):
    while i<len(p) and p[i][0]<=fr+fr0:
        b=p[i][1];i+=1
        if b&0x80:
            lat=(b>>4)&7;c=lat>>1
            if lat&1:vol[c]=b&15
            elif c<3:per[c]=(per[c]&0x3F0)|(b&15)
            else:nz=b&7;lf=0x8000
        else:
            c=lat>>1
            if lat&1:vol[c]=b&15
            elif c<3:per[c]=(per[c]&15)|(b&63)<<4
            else:nz=b&7
    a,e=int(fr*spf),int((fr+1)*spf);t=np.arange(1,e-a+1)
    for c in range(3):
        x=ph[c]+t*3579545/32/max(1,per[c])/SR;out[a:e]+=np.where(x%1<.5,1,-1)*V[vol[c]]*.16;ph[c]=x[-1]%1
    if vol[3]<15:
        k=nph+t*3579545/32/({0:16,1:32,2:64}.get(nz&3) or max(1,per[2]))/SR;st=k.astype(int);seq=[]
        for _ in range(st[-1]+1):
            seq.append(lf&1);lf=(lf>>1)|((((lf&1)^((lf>>3)&1)) if nz&4 else lf&1)<<15)
        out[a:e]+=(np.array(seq)[st]*2-1)*V[vol[3]]*.16;nph=k[-1]%1
w=wave.open('build/trailer.wav','wb');w.setnchannels(1);w.setsampwidth(2);w.setframerate(SR);w.writeframes((np.clip(out,-1,1)*30000).astype('<i2').tobytes());w.close()
ff=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s','256x192','-r','19.973','-i','-','-i','build/trailer.wav','-vf','scale=1024:768:flags=neighbor','-c:v','libx264','-crf','21','-preset','medium','-pix_fmt','yuv420p','-c:a','aac','-b:a','128k','-shortest','-movflags','+faststart','build/cinderwell-gameplay.mp4'],stdin=subprocess.PIPE)
for x in f:ff.stdin.write(open(x,'rb').read()[-256*192*3:])
ff.stdin.close();ff.wait()
