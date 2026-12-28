# Builds the soundtrack (tools/songs.py) and the PCM drums / effects for the 32X PWM.
import os,sys,math
import numpy as np
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__))))
import songs
def carr(o,n,d,t):o.write('const %s %s[%d]={'%(t,n,len(d))+','.join(map(str,d))+'};\n')
with open('gen/songs.c','w') as o:
    L=songs.build()
    for i,d in enumerate(L):carr(o,'song%d'%i,d,'unsigned char')
    o.write('const unsigned char*const songs[7]={song0,song1,song2,song3,song4,song5,song6};\n')
# ---- PCM, 11025 Hz signed 8 bit
R=11025;rng=np.random.default_rng(7);T=lambda s:np.arange(int(s*R))/R
def swp(f0,f1,s,k=3):t=T(s);f=f1+(f0-f1)*np.exp(-k*t/s);return np.sin(2*np.pi*np.cumsum(f)/R)
def lp(x,a):
    y=np.zeros_like(x);v=0
    for i,s in enumerate(x):v+=a*(s-v);y[i]=v
    return y
def nz(s):return rng.uniform(-1,1,int(s*R))
def dec(x,k):return x*np.exp(-k*np.arange(len(x))/len(x))
def notes(ns,d):
    o=np.zeros(int(R*(d*len(ns)+.25)))
    for i,n in enumerate(ns):
        t=T(.3);f=440*2**((n-69)/12);x=(np.sin(2*np.pi*f*t)+.4*np.sin(4*np.pi*f*t)+.2*np.sin(6*np.pi*f*t))*np.exp(-9*t);a=int(i*d*R);x=x[:len(o)-a];o[a:a+len(x)]+=x
    return o
def hp(x):return np.diff(x,prepend=0)*.7
def metal(s):t=T(s);return sum(np.sign(np.sin(2*np.pi*f*t+f)) for f in(1031,1373,1789,2311,3067,4139))/6
def clap(s):
    x=lp(hp(nz(s)),.8);t=T(s);e=sum(np.where(t>=d,np.exp(-(t-d)*(260 if d<.03 else 26)),0) for d in(0,.011,.022,.033));return x*e
def tom(f,s):return np.tanh(1.7*dec(swp(f*1.7,f,s,8),3.8))+np.pad(dec(nz(.015),4)*.35,(0,int(s*R)-int(.015*R)))
S=[dec(np.sign(swp(2400,260,.22))*.5+swp(1800,200,.22)*.6,4),
 dec(lp(nz(.28),.5)+.8*np.sign(swp(190,60,.28)),4),
 dec(lp(nz(1.1),.28)*1.8+.9*swp(130,28,1.1),4.5),
 notes([72,79,84,91,96],.05),
 (lambda n:lp(nz(.7),.35)*np.sin(np.pi*np.arange(n)/n)**.6*1.3+.35*swp(150,900,.7,-1.2)*np.sin(np.pi*np.arange(n)/n))(int(.7*R)),
 np.sin(2*np.pi*440*T(.16))*np.minimum(1,(.16-T(.16))*30),
 dec(np.sign(np.sin(2*np.pi*880*T(.6)))*.4+np.sin(2*np.pi*880*T(.6)),3),
 notes([76,81,85,88],.08),dec(np.sin(2*np.pi*1320*T(.05)),4),notes([76,83,88],.05),
 np.tanh(2.2*dec(swp(210,46,.24,9),3.6))+np.pad(dec(nz(.012),3)*.5,(0,int(.24*R)-int(.012*R))),            # 10 kick
 np.tanh(1.8*(dec(nz(.21),6)*.8+dec(swp(330,185,.21,8),8)*.9+dec(hp(nz(.21)),4)*.35)),                     # 11 snare
 dec(hp(hp(nz(.05))),5),                                                                                  # 12 closed hat
 notes([79,86,91],.045),notes([72,76,79,84,79,84,88,91],.085),
 dec(hp(hp(nz(.32))),4.5),                                                                                # 15 open hat
 dec(hp(nz(1.25))+.45*metal(1.25),5.5),                                                                   # 16 crash
 clap(.2),                                                                                                # 17 clap
 tom(215,.26),tom(150,.32),tom(98,.4)]                                                                    # 18-20 toms
with open('gen/pcm.c','w') as o:
    n=[]
    for i,x in enumerate(S):
        x=x/max(1e-9,abs(x).max())*120;d=[int(v) for v in x];carr(o,'pcm%d'%i,d,'signed char');n.append(len(d))
    # engine: a buzzy two-reed loop, exact number of periods so it is seamless
    m=1024;t=np.arange(m)/m;e=sum(np.sin(2*np.pi*(8*k)*t+k*k)/k**.8 for k in range(1,9))+.7*sum(np.sin(2*np.pi*(8*k+1)*t)/k for k in range(1,6));e=e/abs(e).max()*110
    carr(o,'eng_loop',[int(v) for v in e],'signed char');o.write('const int eng_len=%d;\nconst signed char*const sfx_ptr[]={%s};\nconst int sfx_len[]={%s};\n'%(m,','.join('pcm%d'%i for i in range(len(S))),','.join(map(str,n))))
    print('pcm bytes',sum(n)+m)
