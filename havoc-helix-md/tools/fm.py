"""Mega Drive arrangement of the original Havoc Helix songs (songs.py holds the note data): writes VGM files for xgm2tool.
FM1 bass, FM2 lead, FM3 harmony or echo, FM4+5 chords, PCM drums on the DAC, PSG 1+2 arpeggios, PSG noise hats. PSG 3 is left free for the engine."""
import struct,math,numpy as np,sys,wave
from songs import SONGS,lead,chord,voice_low
YM=7670454;RATE=13300
# operator: mul,det,TL,AR,D1R,D2R,D1L,RR in the order S1 S2 S3 S4 (S1->S2, S3->S4 with algorithm 4)
def P(alg,fb,*ops):return alg,fb,ops
PATCH=dict(
 bass=P(4,5,(1,0,22,31,12,4,4,8),(1,0,6,31,8,3,2,9),(3,1,34,31,17,6,6,8),(1,3,8,31,9,3,3,9)),
 pick=P(4,6,(2,0,24,31,15,5,5,8),(1,0,5,31,9,4,3,10),(5,1,38,31,19,8,8,9),(1,1,12,31,12,5,4,10)),
 brass=P(4,6,(1,2,25,24,7,0,2,7),(1,0,7,27,5,0,1,8),(1,5,29,22,7,0,2,7),(1,6,11,26,5,0,1,8)),
 synth=P(4,4,(2,1,27,31,9,0,3,8),(1,1,8,31,6,1,1,9),(4,5,36,31,12,0,5,8),(1,5,10,31,6,1,1,9)),
 crystal=P(4,2,(4,1,32,31,11,3,5,7),(1,1,7,31,7,3,2,8),(7,5,42,31,14,5,7,7),(2,5,17,31,9,4,3,8)),
 guitar=P(4,7,(1,1,17,31,6,1,2,8),(1,0,9,31,5,2,1,10),(2,3,24,31,8,2,3,8),(1,5,13,31,6,2,2,10)),
 pad=P(4,3,(1,1,34,15,5,0,2,6),(1,2,14,14,4,0,1,6),(2,5,40,14,5,0,2,6),(1,6,16,13,4,0,1,6)),
 pluck=P(4,4,(3,1,30,31,16,6,7,8),(1,1,11,31,11,5,4,8),(2,5,34,31,15,6,6,8),(1,5,14,31,11,5,4,8)))
ARR=dict(title=('bass','brass','brass','pad',0),rust=('pick','guitar','brass','guitar',1),neon=('bass','synth','synth','pluck',0),ice=('pick','crystal','synth','pad',0),win=('bass','brass','brass','pad',0),done=('bass','brass','brass','pad',0))
CHO=[0,1,2,4,5];OPO=[0,8,4,12]          # register offset of S1 S2 S3 S4
class Vgm:
    def __init__(s,n):s.ev=[[] for _ in range(n+1)];s.pcm={};s.busy=set()
    def ym(s,f,port,r,v):
        if f<len(s.ev):s.ev[f].append(bytes((0x52+port,r,v&255)))
    def psg(s,f,v):
        if f<len(s.ev):s.ev[f].append(bytes((0x50,v)))
    def drum(s,f,k):
        while f in s.busy:f+=1
        if f<len(s.ev):s.busy.add(f);s.ev[f].append(('d',k))
class FM:
    """one channel: remembers registers so only changes are written"""
    def __init__(s,V,ch,pan=3):s.V=V;s.ch=ch;s.o=CHO[ch];s.p=s.o>>2;s.c=s.o&3;s.pan=pan;s.pt=None;s.tl=None;s.fq=None;s.on=False
    def patch(s,f,n):
        s.pt=PATCH[n];a,fb,ops=s.pt;c=s.c;w=lambda r,v:s.V.ym(f,s.p,r+c,v)
        for o,(mu,dt,tl,ar,d1,d2,sl,rr) in zip(OPO,ops):w(0x30+o,dt<<4|mu);w(0x40+o,tl);w(0x50+o,0x40|ar);w(0x60+o,d1);w(0x70+o,d2);w(0x80+o,sl<<4|rr);w(0x90+o,0)
        w(0xB0,fb<<3|a);w(0xB4,s.pan<<6|0x00);s.tl=0
    def vol(s,f,v):
        if v==s.tl:return
        s.tl=v
        for k in(1,3):s.V.ym(f,s.p,0x40+OPO[k]+s.c,min(127,s.pt[2][k][2]+v))
    def freq(s,f,m):
        hz=440*2**((m-69)/12);b=max(0,min(7,int((m-12)//12)));fn=int(round(144*hz*2**20/YM/2**(b-1)))
        while fn>2047:b+=1;fn=int(round(144*hz*2**20/YM/2**(b-1)))
        q=(b<<3|fn>>8,fn&255)
        if q!=s.fq:s.fq=q;s.V.ym(f,s.p,0xA4+s.c,q[0]);s.V.ym(f,s.p,0xA0+s.c,q[1])
    def off(s,f):s.V.ym(f,0,0x28,s.o)
    def hit(s,f,m,v=0):s.off(f);s.vol(f,v);s.freq(f,m);s.V.ym(f,0,0x28,0xF0|s.o)
def drums():
    rs=np.random.RandomState(5);t=lambda d:np.arange(int(d*RATE))/RATE;o={}
    x=t(.24);f=48+130*np.exp(-x*34);o['k']=np.sin(2*np.pi*np.cumsum(f)/RATE)*np.exp(-x*13)*1.15+rs.uniform(-1,1,len(x))*np.exp(-x*300)*.5
    x=t(.26);n=rs.uniform(-1,1,len(x));n=n-.55*np.roll(n,1);o['s']=n*np.exp(-x*17)*.75+np.sin(2*np.pi*np.cumsum(185+90*np.exp(-x*40))/RATE)*np.exp(-x*22)*.7
    for k,b in(('t',150),('u',105)):x=t(.28);o[k]=np.sin(2*np.pi*np.cumsum(b+b*.8*np.exp(-x*18))/RATE)*np.exp(-x*11)*1.05+rs.uniform(-1,1,len(x))*np.exp(-x*60)*.25
    x=t(.85);n=rs.uniform(-1,1,len(x));n=n-np.roll(n,1);o['c']=n*np.exp(-x*5.2)*.42+sum(np.sin(2*np.pi*q*x) for q in(3170,4210,5230))*np.exp(-x*8)*.08
    r={}
    for k,v in o.items():
        v=np.tanh(v*1.15);L=int(np.ceil(len(v)/256))*256;v=np.pad(v,(0,L-len(v)));v[-40:]*=np.linspace(1,0,40);r[k]=np.clip(v*118+128,1,255).astype(np.uint8).tobytes()
    return r
KIT=drums();KO=list('kstuc')
def song(name):
    S=SONGS[name];tk=S['tick'];bars=sum(len(s['ch'].split()) for s in S['sec']);n=bars*16*tk+(40 if S['loop']<0 else 0);V=Vgm(n)
    bp,lp,hp,cp,rock=ARR[name];B,Ld,Hm,C1,C2=FM(V,0),FM(V,1),FM(V,2,1),FM(V,3,2),FM(V,4,1)
    V.ym(0,0,0x22,0);V.ym(0,0,0x27,0);V.ym(0,0,0x2B,0x80)
    for c in range(5):V.ym(0,0,0x28,CHO[c])
    for c,p in((B,bp),(Ld,lp),(Hm,hp),(C1,cp),(C2,cp)):c.patch(0,p)
    for v in(0x9F,0xBF,0xDF,0xFF):V.psg(0,v)
    loopf=S['loop']*16*tk if S['loop']>=0 else -1
    pv=[None]*4;pp=[None]*3
    PT=[[1]*(n+80) for _ in(0,1)];PV=[[15]*(n+80) for _ in(0,1,2)];NCT=0xE4
    b0=0
    for si,s in enumerate(S['sec']):
        cs=[chord(c) for c in s['ch'].split()];o=b0*16*tk;L=lead(s['lead']) if s.get('lead') else [];h=s['harm'];hasl=bool(L)
        # lead with delayed vibrato and slides; accents on the beat
        for(st,ln,m,sl) in L:
            f0=o+st*tk;d=ln*tk;v=(0 if st%4==0 else 2);Ld.hit(f0,m-(2 if sl else 0),v)
            g=max(4,d-(3 if ln>2 else 4))
            for f in range(1,g):
                if sl and f<7:Ld.freq(f0+f,m-2*(1-f/6))
                elif f>15 and f%2==0:Ld.freq(f0+f,m+.24*math.sin((f-15)*2*math.pi/11)*min(1,(f-15)/16))
            Ld.off(f0+g)
            if h in('third','octave'):
                root,iv=cs[st//16]
                if h=='octave':q=m-12
                else:c=[m-k for k in range(3,10) if (m-k-root)%12 in [z%12 for z in iv]];q=c[0] if c else m-12
                Hm.hit(f0,q,8);Hm.off(f0+g)
            else:                          # dotted echo on the right
                e=f0+3*tk
                if e+g<o+len(cs)*16*tk:Hm.hit(e,m,18);Hm.off(e+min(g,max(4,int(g*.8))))
        for bi,(root,iv) in enumerate(cs):
            bo=o+bi*16*tk;r=voice_low(root,28);pat=s['bass']
            for i,c in enumerate(pat):
                if c=='.':continue
                ln=1
                while i+ln<16 and pat[i+ln]=='.' and ln<4:ln+=1
                f=bo+i*tk;B.hit(f,r+{'0':0,'7':7,'c':12}[c]+(12 if r<31 else 0),0 if i%4==0 else 3);B.off(f+max(3,ln*tk-2))
            tones=sorted(voice_low((root+q)%12,52) for q in iv)
            # chord bed: sustained pads, or driven power chords with the bass rhythm
            if rock and hasl:
                gp=['x..x..x.x..x..x.','x.xx..x.x.xx..x.'][si%2]
                for i,c in enumerate(gp):
                    if c=='x':
                        f=bo+i*tk;rt=voice_low(root,40);l=2 if i%8==0 else 1
                        C1.hit(f,rt,10);C2.hit(f,rt+7,10);C1.off(f+l*tk+1);C2.off(f+l*tk+1)
            elif cp=='pluck':
                for i,c in enumerate('x..x..x...x..x..'):
                    if c=='x':f=bo+i*tk;a=tones;C1.hit(f,a[i%len(a)]+12,6);C2.hit(f,a[(i+1)%len(a)]+12,6);C1.off(f+2*tk);C2.off(f+2*tk)
            else:
                C1.hit(bo,tones[0]+(12 if tones[0]<55 else 0),4 if hasl else 0);C2.hit(bo,tones[1]+(12 if tones[1]<55 else 0),4 if hasl else 0);C1.off(bo+16*tk-3);C2.off(bo+16*tk-3)
            # sparkling PSG line with its own echo
            up=[t+12 for t in tones]+[t+24 for t in tones];sq=[0,2,1,3,2,4,3,5,4,3,5,2,4,1,3,2]
            hit={'arp':'x.xxx.x.x.xxx.x.','gate':'x.xxx.xxx.xxx.xx','stab':'..x...x...x...x.','swell':'x...x...x...x...','run':'x'*16,'third':'x.x.x.x.x.x.x.x.','octave':'x...x.x.x...x.x.','':''}[h].ljust(16,'.')
            for i in range(16):
                if hit[i]!='x':continue
                m=up[sq[i]%len(up)];p=max(1,min(1023,round(3579545/32/(440*2**((m-69)/12)))))
                for f in range(tk*2):
                    q=bo+i*tk+f;a=int((5 if i%4==0 else 7)+(1 if hasl else 0)+f*.75)
                    if a<15:PT[0][q]=p;PV[0][q]=min(a,15)
                    e=q+3*tk
                    if e<n:PT[1][e]=p;PV[1][e]=min(15,a+4)
        kd,sn,hh=[x.ljust(16,'.') for x in s['dr']]
        if si and any(c!='.' for c in kd+sn) or (si==0 and name not in('win','done')):V.drum(o,'c')
        for bi in range(len(cs)):
            last=bi==len(cs)-1 and s['dr'][1]!='' and S['loop']>=0
            for i in range(16):
                f=o+(bi*16+i)*tk
                if last and i>=10 and i%1==0 and i!=11:V.drum(f,'s' if i in(10,12) else 't' if i<14 else 'u');continue
                if sn[i]=='x':V.drum(f,'s')
                elif kd[i]=='x' and not(si and bi==0 and i==0):V.drum(f,'k')
                if hh[i]=='x':
                    op=i%4==2
                    for q in range(tk):
                        a=int((5 if op else 7)+q*(1.3 if op else 2.8));PV[2][f+q]=min(15,a)
        b0+=len(cs)
    # flatten the PSG tracks
    st=[[None,None] for _ in(0,1)];nv=None
    for f in range(n):
        if f==loopf:st=[[None,None] for _ in(0,1)];nv=None
        if f==0 or f==loopf:V.psg(f,0xE4)
        for c in(0,1):
            v=PV[c][f];p=PT[c][f]
            if v<15 and st[c][0]!=p:V.psg(f,0x80|c<<5|p&15);V.psg(f,p>>4);st[c][0]=p
            if st[c][1]!=v:V.psg(f,0x90|c<<5|v);st[c][1]=v
        if PV[2][f]!=nv:nv=PV[2][f];V.psg(f,0xF0|nv)
    if S['loop']<0:
        for c in(B,Ld,Hm,C1,C2):c.off(n-20)
        for v in(0x9F,0xBF,0xFF):V.psg(n-1,v)
    # serialise
    used=[k for k in KO if any(e==('d',k) for fr in V.ev for e in fr)];d=bytearray()
    for k in used:b=KIT[k];d+=bytes((0x67,0x66,0))+struct.pack('<I',len(b))+b
    d+=bytes((0x90,0,2,0,0x2A,0x91,0,0,1,0,0x92,0))+struct.pack('<I',RATE);lp=None
    for f in range(n):
        if f==loopf:lp=len(d)
        for e in V.ev[f]:
            if e[0]=='d':d+=bytes((0x95,0))+struct.pack('<H',used.index(e[1]))+b'\0'
            else:d+=e
        d+=b'\x62'
    d+=b'\x66';hd=bytearray(0x100);hd[0:4]=b'Vgm ';w=lambda o,v:struct.pack_into('<I',hd,o,v)
    w(4,len(d)+0x100-4);w(8,0x160);w(0xC,3579545);w(0x18,n*735);w(0x24,60);struct.pack_into('<HBB',hd,0x28,9,16,0);w(0x2C,YM);w(0x34,0x100-0x34)
    if lp is not None:w(0x1C,0x100+lp-0x1C);w(0x20,(n-loopf)*735)
    open(f'../res/music/{name}.vgm','wb').write(bytes(hd+d));print(name,'%.1fs'%(n/60),len(d),'bytes')
def sfx():
    rs=np.random.RandomState(2);T=lambda d:np.arange(int(d*RATE))/RATE;ph=lambda f:2*np.pi*np.cumsum(f)/RATE;N=lambda x:rs.uniform(-1,1,len(x));sq=lambda p,k=3:np.tanh(np.sin(p)*k)
    def lp(x,a):
        y=np.zeros_like(x);s=0
        for i,v in enumerate(x):s+=(v-s)*(a[i] if np.ndim(a) else a);y[i]=s
        return y
    o={}
    x=T(.05);o['tick']=sq(ph(0*x+1150))*np.exp(-x*60)*.6
    x=T(.22);o['ok']=(sq(ph(np.where(x<.07,880,1320.)))*.5+np.sin(ph(np.where(x<.07,1760,2640.)))*.4)*np.exp(-x*12)
    x=T(.16);o['back']=sq(ph(700-1700*x))*np.exp(-x*14)*.6
    x=T(.28);o['beep']=(sq(ph(0*x+440),2)*.6+np.sin(ph(0*x+880))*.3)*np.exp(-np.maximum(x-.12,0)*22)
    x=T(.6);o['go']=(sq(ph(0*x+880),2)*.6+np.sin(ph(0*x+1760))*.3)*np.exp(-np.maximum(x-.25,0)*10)
    x=T(.9);o['boom']=np.tanh((lp(N(x),.55*np.exp(-x*4)+.03)*2.6+np.sin(ph(90*np.exp(-x*4)+28))*1.1)*np.exp(-x*3.6)*1.6)
    x=T(.24);o['hit']=np.tanh((lp(N(x),.6)*1.4+sum(np.sin(2*np.pi*f*x) for f in(410,763,1290))*.35)*np.exp(-x*19)*1.5)
    x=T(.75);e=np.minimum(x/.12,1)*np.exp(-np.maximum(x-.15,0)*4.5);o['boost']=(lp(N(x),.12+.6*np.minimum(x/.25,1)*np.exp(-x*1.5))*1.5+sq(ph(110+420*np.minimum(x/.3,1)),1.5)*.3)*e
    x=T(.45);w=np.sin(2*np.pi*23*x);o['skid']=(np.sin(ph(1180+70*w+N(x)*160))*.5+lp(N(x),.7)*.4)*np.minimum(x/.03,1)*np.exp(-np.maximum(x-.2,0)*9)
    x=T(.26);o['thud']=np.tanh((np.sin(ph(120*np.exp(-x*14)+42))*1.5+lp(N(x),.25)*1.2)*np.exp(-x*13)*1.4)
    x=T(.6);a=[523,659,784,1047];o['fix']=sum(np.where(x>=k*.07,np.sin(2*np.pi*f*x)*np.exp(-np.maximum(x-k*.07,0)*9),0) for k,f in enumerate(a))*.45
    x=T(.8);a=[784,988,1175,1568];o['lap']=sum(np.where(x>=k*.08,sq(2*np.pi*f*x,1.6)*np.exp(-np.maximum(x-k*.08,0)*7),0) for k,f in enumerate(a))*.33
    x=T(.35);o['buy']=(np.sin(ph(np.where(x<.06,1568,2093.)))*.6+N(x)*np.exp(-x*80)*.5)*np.exp(-x*9)
    x=T(.2);o['no']=sq(ph(0*x+160),4)*.55*np.exp(-np.maximum(x-.12,0)*30)
    for k,v in o.items():
        v=v/max(.01,np.abs(v).max())*.92;v[-30:]*=np.linspace(1,0,30);w=wave.open(f'../res/sfx/{k}.wav','wb');w.setnchannels(1);w.setsampwidth(2);w.setframerate(RATE);w.writeframes((v*32000).astype('<i2').tobytes());w.close()
    return list(o)
if __name__=='__main__':
    for n in SONGS:song(n)
    k=sfx();open('../res/audio.res','w').write(''.join(f'XGM2 mus_{n} "music/{n}.vgm"\n' for n in SONGS)+''.join(f'WAV sfx_{n} "sfx/{n}.wav" XGM2\n' for n in k))
