# soundtrack and effects.  the tunes are the original Tideline GT melodies; the arrangement, solos, key changes, FM voices and drum kit are new.
# out: res/snd/*.vgm (YM2612 + PSG + sampled drums) and res/snd/*.wav (effects)
import sys,struct,wave,os,numpy as np
SR=13300;r=np.random.RandomState(7)
T=lambda s:np.arange(int(SR*s))/SR
def lp(x,f):
    a=1-np.exp(-2*np.pi*f/SR);y=np.zeros_like(x);z=0.
    for i,v in enumerate(x):z+=a*(v-z);y[i]=z
    return y
def hp(x,f):return x-lp(x,f)
def noise(n):return r.uniform(-1,1,n)
def env(t,d):return np.exp(-t/d)
def nrm(x,p=.95):return x/np.abs(x).max()*p
def fade(x,n=60):x=x.copy();n=min(n,len(x));x[-n:]*=np.linspace(1,0,n);return x
def kick():t=T(.21);f=50+150*np.exp(-t/.022)+260*np.exp(-t/.004);p=2*np.pi*np.cumsum(f)/SR;return nrm(np.tanh(1.8*np.sin(p)*env(t,.085))+.25*hp(noise(len(t)),2500)*env(t,.004))
def snare(d=.19):t=T(d);b=np.sin(2*np.pi*np.cumsum(185+60*np.exp(-t/.012))/SR)*env(t,.055)+.5*np.sin(2*np.pi*332*t)*env(t,.035);n=hp(noise(len(t)),1100);return nrm(np.tanh(1.5*(.75*b+.85*n*env(t,.062)+.25*n*env(t,.012))))
def hat(d,l):t=T(l);m=sum(np.sign(np.sin(2*np.pi*f*t)) for f in(2730,3410,4180,4970,5510,6230));return nrm(hp(hp(.12*m+noise(len(t)),4300),3800)*env(t,d))
def crash():t=T(.95);m=sum(np.sin(2*np.pi*f*t+i) for i,f in enumerate((2210,2873,3607,4421,5233,5871)));return nrm(hp(noise(len(t))+.13*m,2400)*(env(t,.30)+.5*env(t,.03)))
def tom(f0):t=T(.27);return nrm(np.tanh(1.4*np.sin(2*np.pi*np.cumsum(f0*(1+.9*np.exp(-t/.025)))/SR)*env(t,.10))+.12*noise(len(t))*env(t,.01))
def clap():t=T(.17);n=hp(lp(noise(len(t)),4800),900);e=sum(np.where(t>=o,np.exp(-np.maximum(t-o,0)/(.006 if o<.03 else .055)),0) for o in(0,.011,.022,.031));return nrm(n*e)
def conga(f0,d=.09):t=T(.19);return nrm(np.sin(2*np.pi*np.cumsum(f0*(1+.22*np.exp(-t/.012)))/SR)*env(t,d)+.2*hp(noise(len(t)),1500)*env(t,.006))
def rim():t=T(.06);return nrm(np.sin(2*np.pi*1720*t)*env(t,.010)+.7*np.sin(2*np.pi*640*t)*env(t,.014)+.3*noise(len(t))*env(t,.004))
def shaker():t=T(.075);return nrm(hp(noise(len(t)),4600)*np.minimum(1,t/.02)*env(np.maximum(t-.02,0),.018))
def mix(*p):n=max(len(x) for x,_ in p);o=np.zeros(n);[o.__setitem__(slice(0,len(x)),o[:len(x)]+x*g) for x,g in p];return np.tanh(o*1.05)
k,s,h,o,c=kick(),snare(),hat(.016,.05),hat(.075,.20),crash();cl=clap();cg1,cg2=conga(330),conga(215);rm=rim();sh=shaker()
KIT={'k':.98*k,'K':mix((k,.95),(h,.32)),'s':.86*s,'S':mix((s,.84),(h,.25)),'g':fade(s[:1300]*.30),'h':.34*h,'H':.22*h,'o':.33*o,'O':mix((k,.92),(o,.30)),'c':mix((k,.8),(c,.60)),'1':.80*tom(196),'2':.82*tom(142),'3':.85*tom(98),
 'p':mix((s,.75),(cl,.55)),'a':.50*cg1,'b':.55*cg2,'r':mix((rm,.55),(sh,.22)),'x':.26*sh,'X':mix((k,.72),(sh,.28))}
KIT={n:np.clip(fade(v)*126,-127,127).round().astype(int) for n,v in KIT.items()}
# ------------------------------------------------------------------ scores: melodies, chords and grooves come from the original music.py
src=open('orig/music.py').read();calls=[];ns={'__name__':'m'};pre,post=src.split('def layout(s,base):');exec(pre,ns);sec0=ns['section']
def section(name,*a,**k):
    q=name.split()[-1];q='title%s'%q if name.startswith('title') else 'finish' if name=='finish' else q;return [b+(q,) for b in sec0(name,*a,**k)]
ns['section']=section;ns['build']=lambda step,secs,loop:calls.append((step,secs,loop));ns['build_fm']=lambda *a:None;exec('def layout(s,base):'+post.split("if __name__")[0],ns)
note,per,chord,up=(ns[q] for q in('note','per','chord','up'))
SOLO={0:('G D Em C G D C D','B5:1 D6:1 B5:1 G5:1 A5:1 B5:1 D6:2 E6:3 D6:1 B5:2 G5:2|A5:1 B5:1 A5:1 F#5:1 D5:2 F#5:2 A5:3 D6:3 C6:2|B5:1 G5:1 E5:1 G5:1 B5:2 E6:2 D6:1 B5:1 G5:1 B5:1 E5:4|C6:1 E6:1 C6:1 G5:1 E5:2 G5:2 C6:2 D6:2 E6:4|D6:3 B5:3 G5:2 B5:1 C6:1 D6:1 E6:1 D6:2 B5:2|F#6:3 E6:1 D6:2 A5:2 D6:1 E6:1 F#6:2 A6:4|G6:2 E6:2 C6:2 E6:2 G6:1 E6:1 C6:1 G5:1 E5:4|F#5:1 A5:1 D6:1 F#6:1 A6:4 F#6:2 D6:2 A5:4'),
 1:('Em C D Bm Em C Am B','E6:2 D6:1 B5:1 G5:2 B5:2 E6:4 G6:2 F#6:2|E6:3 C6:3 G5:2 C6:2 D6:2 E6:4|D6:2 A5:2 F#5:2 A5:2 D6:3 E6:3 F#6:2|F#6:4 D6:2 B5:2 F#5:4 B5:2 D6:2|G6:3 F#6:3 E6:2 B5:4 G5:2 B5:2|C6:1 D6:1 E6:1 G6:1 E6:2 C6:2 G5:4 E5:4|A5:2 C6:2 E6:2 A6:2 G6:2 E6:2 C6:2 A5:2|B5:2 D#6:2 F#6:4 D#6:2 B5:2 F#5:4'),
 2:('CM7 Am7 FM7 G Em7 Am7 Dm7 G','G5:3 B5:3 C6:2 E6:4 D6:2 C6:2|A5:2 C6:2 E6:3 D6:1 C6:4 A5:4|A5:3 C6:3 E6:2 C6:2 A5:2 F5:4|G5:2 B5:2 D6:4 F6:2 D6:2 B5:4|E6:3 D6:3 B5:2 G5:4 B5:4|C6:2 E6:2 G6:3 E6:1 C6:2 A5:2 E5:4|F5:2 A5:2 C6:2 D6:2 F6:4 D6:2 C6:2|B5:4 D6:4 G5:6 -:2'),
 3:('Dm Bb C Am Dm Bb Gm A','D6:1 F6:1 D6:1 A5:1 F5:1 A5:1 D6:2 F6:2 E6:2 D6:4|D6:1 Bb5:1 F5:1 Bb5:1 D6:2 F6:2 Bb5:4 D6:4|E6:1 C6:1 G5:1 C6:1 E6:2 G6:2 E6:2 C6:2 G5:4|A5:1 C6:1 E6:1 A6:1 G6:2 E6:2 C6:4 A5:4|D6:2 A6:2 F6:1 E6:1 D6:2 A5:1 D6:1 F6:2 A6:4|F6:3 D6:3 Bb5:2 D6:1 F6:1 Bb6:2 F6:4|G6:2 D6:2 Bb5:2 G5:2 Bb5:1 D6:1 G6:2 Bb6:4|A6:2 E6:2 C#6:2 E6:2 A5:2 C#6:2 E6:4')}
# drum grooves in 16ths (one letter per hit; capitals carry a hat or a cymbal), one bar each; fills close every fourth and eighth bar
GR={0:dict(intro=['KxhxKxhxKxhxKxhx','K.h.K.h.K.h.K.ss'],A=['K.hHS.hKh.KhS.hg','K.hHS.hKhgKhS.o.'],B=['K.hKS.hhK.hKS.oh','K.hKS.hhKhhKS.ho'],A2=['K.hhS.KhhgKhS.og','KghhS.KhhKKhS.ho'],C=['K.h.h.h.p.h.h.hh','K.h.h.K.p.h.hghh'],solo=['K.hHS.hKhKKhS.ho','KghHS.hKhKKhSghg'],up=['K.oKS.ohK.oKS.oh','K.oKS.ohKhoKSgoh']),
 1:dict(intro=['X.x.x.x.X.x.x.x.','X.x.r.x.X.x.r.xx'],A=['K..hS..KhK.hS.h.','K..hS..KhKghS.hg'],B=['K.h.S.h.KhK.S.o.','K.h.S.hKKhK.S.oh'],A2=['K.hHSghKhK.hSghg','K.hHSghKhKKhS.og'],C=['K.....h.s.....h.','K.....h.s...K.hh'],solo=['K.hKS.hgKhKhS.o.','KghKS.hgKhKhSgoh'],up=['K.oKS.o.KhKoS.oh','K.oKS.ohKhKoSgoh']),
 2:dict(intro=['X.xar.xbXaxar.xb','X.xar.xbXaxar.ab'],A=['X.xar.xbXaxar.xb','X.xar.xbXaxaraab'],B=['K.haS.hbKahKS.ha','K.haS.hbKahKSaha'],A2=['X.harahbXaharahb','K.harahbKaharaab'],C=['K.haS.hKhaKhS.o.','KghaS.hKhaKhSgoh'],solo=['K.haSghbKahKS.oa','KghaSghbKahKSgoh'],up=['K.oaS.oKKaoKS.oh','K.oaS.oKKaoKSgoh']),
 3:dict(intro=['K.h.K.h.K.h.K.h.','K.h.K.h.KhK.KsKs'],A=['K.hKS.hKK.hKS.hg','K.hKS.hKKgKhS.oh'],B=['K.K.S.hKh.K.S.o.','K.K.S.hKhKK.S.oh'],A2=['KhhKShhKKhhKShhg','KhhKSghKKhKhSgoh'],C=['KhKhpgKhKhKhpghh','KhKhpgKhKhKKpgoh'],solo=['KhKKSgKhKhKKSghg','KhKKSgKhKKKhSgoh'],up=['OhKhShoKOhKhSho.','OhKhShoKOhKKShoh'])}
FILL={0:['K.h.S.h.S.ss1123','S.ssS.111.222.33'],1:['K..hS..KS.s.1.23','SgssSg1.1g2.23.3'],2:['X.xar.xbaabbaab.','K.haSaab11a22b33'],3:['KhKhS.ssSs112233','SsssKs11K122K233']}
# patch: alg|fb<<3, then operators in register order S1,S3,S2,S4 as (dt/mul,tl,rs/ar,am/d1r,d2r,d1l/rr)
P={'lead':(0x2C,[(0x71,0x1C,0x5F,0x08,0x02,0x26),(0x32,0x24,0x5F,0x09,0x02,0x26),(0x01,0x05,0x5C,0x05,0x01,0x17),(0x31,0x0B,0x5C,0x05,0x01,0x17)]),
 'brass':(0x34,[(0x71,0x18,0x52,0x0A,0x01,0x26),(0x31,0x1F,0x50,0x09,0x01,0x26),(0x01,0x00,0x56,0x04,0x00,0x18),(0x32,0x08,0x56,0x05,0x01,0x18)]),
 'gtr':(0x3B,[(0x31,0x1E,0x5F,0x04,0x01,0x15),(0x01,0x22,0x5F,0x05,0x01,0x15),(0x72,0x24,0x5F,0x06,0x02,0x25),(0x01,0x03,0x5E,0x04,0x01,0x17)]),
 'soft':(0x14,[(0x02,0x2C,0x54,0x0A,0x02,0x36),(0x31,0x30,0x52,0x08,0x02,0x36),(0x01,0x05,0x54,0x04,0x01,0x17),(0x71,0x0D,0x53,0x04,0x01,0x17)]),
 'flute':(0x0C,[(0x02,0x30,0x50,0x06,0x01,0x27),(0x01,0x36,0x4F,0x08,0x01,0x27),(0x01,0x04,0x50,0x02,0x00,0x17),(0x71,0x0C,0x4F,0x03,0x00,0x17)]),
 'keys':(0x24,[(0x01,0x26,0x5F,0x0B,0x04,0x46),(0x0E,0x34,0x9F,0x13,0x0A,0xA7),(0x31,0x05,0x5F,0x09,0x05,0x27),(0x71,0x0B,0x5F,0x0A,0x05,0x37)]),
 'bell':(0x04,[(0x04,0x22,0x5F,0x0C,0x05,0x47),(0x07,0x2C,0x9F,0x10,0x07,0x67),(0x01,0x06,0x5F,0x0A,0x06,0x26),(0x02,0x0E,0x5F,0x0B,0x06,0x36)]),
 'bass':(0x28,[(0x01,0x18,0x5F,0x0E,0x04,0x48),(0x03,0x26,0x5F,0x12,0x06,0x58),(0x00,0x1E,0x5F,0x0C,0x04,0x48),(0x01,0x02,0x1F,0x06,0x04,0x28)]),
 'slap':(0x32,[(0x01,0x1A,0x9F,0x10,0x06,0x59),(0x05,0x2A,0x9F,0x16,0x08,0x89),(0x01,0x1C,0x5F,0x0E,0x05,0x49),(0x01,0x01,0x1F,0x08,0x05,0x29)]),
 'pad':(0x1C,[(0x02,0x28,0x5F,0x0C,0x04,0x46),(0x4E,0x38,0x9F,0x12,0x08,0x96),(0x31,0x0E,0x5F,0x0B,0x05,0x36),(0x71,0x10,0x5F,0x0B,0x05,0x36)]),
 'clav':(0x35,[(0x01,0x1B,0x9F,0x0E,0x07,0x58),(0x33,0x0C,0x5F,0x0F,0x09,0x59),(0x01,0x0C,0x5F,0x0E,0x08,0x49),(0x72,0x10,0x5F,0x10,0x09,0x59)]),
 'strings':(0x1C,[(0x71,0x22,0x4F,0x04,0x01,0x15),(0x32,0x2A,0x4F,0x04,0x01,0x15),(0x01,0x0E,0x4D,0x02,0x00,0x15),(0x31,0x10,0x4D,0x02,0x00,0x15)])}
CAR={p:(2,3) for p in P};CAR['bass']=CAR['slap']=CAR['gtr']=(3,);CAR['clav']=(1,2,3)
PART=set(filter(None,os.environ.get('SOLO','').split(',')))
MIX=dict(lead=2,echo=11,harm=9,chord=-6,bass=1)
STY={0:dict(A='lead',B='brass',A2='lead',C='keys',solo='gtr',up='brass',intro='lead',bass='slap',ch='clav',pad='strings',psg=3),
 1:dict(A='bell',B='lead',A2='lead',C='flute',solo='gtr',up='brass',intro='lead',bass='bass',ch='pad',pad='strings',psg=3),
 2:dict(A='flute',B='soft',A2='flute',C='keys',solo='keys',up='soft',intro='flute',bass='slap',ch='keys',pad='pad',psg=5),
 3:dict(A='gtr',B='brass',A2='gtr',C='lead',solo='lead',up='brass',intro='gtr',bass='bass',ch='clav',pad='strings',psg=3),
 4:dict(title1='keys',title2='flute',title3='soft',bass='bass',ch='keys',pad='strings',psg=5),5:dict(finish='brass',bass='slap',ch='pad',pad='strings',psg=3)}
def fnum(n):
    f=440*2**((n-57)/12);b=1
    while b<7:
        v=round(144*f*(1<<20)/7670453/(1<<(b-1)))
        if v<1300:break
        b+=1
    return v,b
HIT={'stab':(2,6,10,14),'push':(0,3,6,8,11,14)};HIT2={'stab':(2,5,10,13),'push':(0,3,6,10,12)}
VIB=[0,1,2,1,0,-1,-2,-1]
def make(si,step,secs,loop):
    bars=[b+(0,) for s_ in secs for b in s_];st=STY[si]
    if si in SOLO:   # new material: an eight-bar solo over the verse, then the chorus a tone higher
        ch,m=SOLO[si];ds=ch.split();cb=[b for b in bars if b[7]=='B'];base=[b for b in bars if b[7]=='A2']
        bars+=[(ds[i],x.strip(),'push' if i%2==0 else 'stab',base[i][3],'','solo',i==0,'solo',0) for i,x in enumerate(m.split('|'))]
        bars+=[b[:6]+(i==0,'up',2) for i,b in enumerate(cb)]
    B=16*step;fr=len(bars)*B;lf=(loop or 0)*B;ev=[([],[[],[]],[]) for _ in range(fr)];seen={}
    on=lambda p:not PART or p in PART
    def new(f,k_,v):
        k_=(k_,f>=lf)
        if seen.get(k_)==v:return False
        seen[k_]=v;return True
    def w(f,c_,reg,v):ev[f][1][c_//3].append((reg+c_%3,v))
    def freq(f,c_,n,bend=0):
        v,b=fnum(n);v+=round(bend*v/400);x=(b<<3|v>>8,v&255)
        if new(f,('f',c_),x):w(f,c_,0xA4,x[0]);w(f,c_,0xA0,x[1])
    def key(f,c_,o_):
        if f<fr:ev[f][1][0].append((0x28,(0xF0 if o_ else 0)|(c_ if c_<3 else c_+1)))
    def patch(f,c_,name,pan):
        if new(f,('i',c_),(name,pan)):
            a,ops=P[name];w(f,c_,0xB0,a);w(f,c_,0xB4,pan)
            for i,q in enumerate(ops):
                for rr,v in zip((0x30,0x40,0x50,0x60,0x70,0x80),q):w(f,c_,rr+i*4,v)
            seen[('t',c_),f>=lf]=0
    def tl(f,c_,name,add):
        if new(f,('t',c_),add):
            for i in CAR[name]:w(f,c_,0x40+i*4,max(0,min(127,P[name][1][i][1]+add)))
    def play(f,c_,name,pan,n,add,l,part,vib=False,slide=None):
        if f>=fr-1 or not on(part):return
        patch(f,c_,name,pan);tl(f,c_,name,add)
        if slide is not None:freq(f,c_,slide+(n-slide)*.55);freq(f+1,c_,slide+(n-slide)*.85);freq(min(fr-1,f+2),c_,n)
        else:freq(f,c_,n)
        key(f,c_,1);e=min(fr-1,f+max(2,l))
        if vib:
            for g in range(f+13,e,2):freq(g,c_,n,VIB[(g//2)%8]*min(1,(g-f-11)/14)*1.1)
        key(e,c_,0)
    def tone(f,c_,n,v,det=0):
        if not on('psg'):v=15
        if v<15:
            p=per(n)+det
            if new(f,('p',c_),p):ev[f][0].extend((0x80|c_<<5|p&15,p>>4))
        if new(f,('v',c_),v):ev[f][0].append(0x90|c_<<5|v)
    def hit(f,d):
        if on('drums') and f<fr:ev[f][2][:]=[d]
    for c_ in range(6):key(0,c_,0)
    ev[0][1][0].append((0x22,0));ev[0][1][0].append((0x27,0));ev[0][0].extend((0x9F,0xBF))
    if loop:
        for c_ in range(6):key(lf,c_,0)
    role=lambda b:bars[b][7];seq=[]
    for b,x in enumerate(bars):
        t=0
        for z in x[1].split():
            n,l=z.split(':');l=int(l)
            if n!='-':seq.append((b,t,note(n)+x[8],l))
            t+=l
    prev=None
    for i,(b,t,n0,l) in enumerate(seq):
        f=b*B+t*step;rl=role(b);name=st[rl];octv=0 if name in('brass','bell','flute') and rl!='solo' else -12
        if rl=='finish':octv=0
        n=n0+octv;L=l*step-(1 if l<=1 else 2);acc=0 if t%4==0 else 2;near=prev is not None and prev[1]==f and 0<abs(prev[0]-n)<=4 and l>1
        sl=prev[0] if near else n-1.2 if (l>=4 and name in('gtr','brass','lead') and t%8==0) else None   # scoop into long notes
        play(f,0,name,0xC0,n,MIX['lead']+acc,L,'lead',True,sl);prev=(n,f+l*step);nxt=seq[i+1] if i+1<len(seq) else None
        pcs=[(q+bars[b][8])%12 for q in chord(bars[b][0])[1]]
        if rl in('B','C','finish','up') or (rl=='solo' and l>=3):
            if l>=2 or rl=='up':hn=max(m for m in range(n-9,n-2) if m%12 in pcs);play(f,1,'lead' if name!='brass' else 'brass',0xC0,hn,MIX['harm']+acc,L,'harm',True)
        elif rl=='A2' and l>=2:play(f,1,'soft' if si!=2 else 'bell',0x80 if t%8<4 else 0x40,n+12,MIX['harm']+4+acc,L,'harm',True)
        else:   # dotted echo, alternating sides
            fe=f+3*step;le=min(L,(nxt[0]*B+nxt[1]*step-f if nxt else 9999)-1)
            if not(f<lf<=fe) and le>2:play(fe,1,name,0x80 if (t//4)&1 else 0x40,n,MIX['echo']+acc,le,'echo')
    for b,x in enumerate(bars):
        cname,ld,harm,bp,dp,sty,crash_,rl,tr=x;root,pcs=chord(cname);root+=tr;pcs=[(q+tr)%12 for q in pcs];f0=b*B;nsx=sorted(up(q,45) for q in pcs);low=up(root%12,28);last=b+1==len(bars) or role(b+1)!=rl;bi=next(i for i in range(b,-1,-1) if i==0 or role(i-1)!=rl);bi=b-bi
        nb=bars[(b+1)%len(bars)];nr=up((chord(nb[0])[0]+nb[8])%12,28);title=rl.startswith('title')
        # bass: pattern from the original groove, with octave pops, ghost notes and a chromatic walk into the next chord
        pops=st['bass']=='slap' and not title
        for q in range(16):
            g=bp[q]
            if g in'x5o':
                n={'x':low,'o':low+12,'5':low+7 if low+7<47 else low-5}[g]
                if q>=13 and nr!=low and not title:n=nr+(2 if nr<low else -1)
                h_=q+1
                while h_<16 and bp[h_]=='-':h_+=1
                ln=(h_-q)*step-2
                if pops:ln=min(ln,step*2-2)
                play(f0+q*step,2,st['bass'],0xC0,n,MIX['bass']+(0 if q%4==0 else 3),ln,'bass')
            elif pops and g=='-' and q%4==3 and bp[q-1]!='.' and rl in('A2','solo','up','B'):play(f0+q*step,2,'slap',0xC0,low+12,MIX['bass']+5,step-2,'bass')
        # chords: third and seventh (or fifth) on two FM voices, root left to the bass
        a,bb=(nsx[1],nsx[-1]) if len(nsx)>3 else (nsx[1],nsx[2]);root_top=nsx[0]
        if bi%2 and not title:a,bb=bb,a+12
        if harm in HIT:
            H_=(HIT if bi%2==0 else HIT2)[harm]
            for i,q in enumerate(H_):
                f=f0+q*step;L=min(step*3//2+(step if q%4==0 else 0),f0+B-f-1);acc=0 if q in(0,6,10) else 3
                for c_,n,pan in((3,a,0x80),(4,bb,0x40)):play(f,c_,st['ch'],pan,n,MIX['chord']+acc+(3 if rl=='solo' else 0),L,'chord')
        else:
            for c_,n,pan in((3,a,0x80),(4,bb,0x40)):play(f0,c_,st['pad'],pan,n,MIX['chord']+(6 if harm=='arp' else 3),B-3,'chord')
        # PSG: broken chords that open up as the song builds; second square answers a dotted eighth later, a hair sharp
        ar=nsx+[nsx[0]+12];dens={'intro':2,'A':2,'B':1,'A2':1,'C':1,'solo':2,'up':1,'title1':2,'title2':2,'title3':1,'finish':1}[rl];patn=([0,1,2,3,2,1],[0,2,1,3,1,2],[3,2,1,0,1,2])[(b//2)%3 if dens==1 else 0]
        for q in range(16):
            for o_ in range(step):
                f=f0+q*step+o_;a_=(q%dens)*step+o_;i=q//dens;v=(st['psg']-(1 if harm=='arp' else 0))+min(8,a_//2+(a_>3));tone(f,0,ar[patn[i%6]%len(ar)]+12,min(15,v));i=(q-3)//dens;tone(f,1,ar[patn[i%6]%len(ar)]+12,min(15,v+3),1)
        # drums
        if si in GR:
            g=GR[si][rl];n8=sum(1 for q in range(len(bars)) if role(q)==rl and abs(q-b)<9 and q-bi+b>=0);pat=g[bi%2]
            if last:pat=FILL[si][1]
            elif bi%4==3:pat=FILL[si][0] if bi%8!=7 else FILL[si][1]
        elif rl=='title1':pat='................'
        elif rl=='title2':pat=('X...x...r...x...','X...x...r...x.x.')[bi%2] if bi<7 else 'X...x...r.r.r.gg'
        elif rl=='title3':pat=('K.h.r.h.X.h.r.hx','K.h.r.hXX.h.r.oh')[bi%2] if bi<7 else 'K.h.S.h.S.ss1123'
        else:pat=('K.hKS.ohK.hKS.oh','K.hKS.ohKhhKS.oh','K.hKS.hhS.ss1123','c...............')[bi]
        if crash_ and pat[0]!='.':pat='c'+('..' if step<8 else '.')+pat[(3 if step<8 else 2):]
        for q in range(16):
            if pat[q]!='.':hit(f0+q*step,pat[q])
    for c_ in range(6):key(fr-1,c_,0)
    if loop is None:
        for z in range(110):ev.append(([],[[],[]],[]))
        ev[fr+1][0].extend((0x9F,0xBF))
    return ev,(lf if loop is not None else None)
order=list(KIT);BANK=b''.join(bytes((v+128)&255 for v in KIT[n]) for n in order);OFFS={};z=0
for n in order:OFFS[n]=(z,len(KIT[n]));z+=len(KIT[n])
def vgm(name,ev,lf):
    d=bytearray()
    for n in order:x=bytes(int(v)+128 for v in KIT[n]);d+=b'\x67\x66\x00'+struct.pack('<I',len(x))+x
    d+=bytes((0x90,0,2,0,0x2A,0x91,0,0,1,0,0x92,0))+struct.pack('<I',SR);loop=0
    for f,(p,ys,dr) in enumerate(ev):
        if f==lf:loop=len(d);d+=b''
        kon=[x for x in ys[0] if x[0]==0x28 and x[1]>15];koff=[x for x in ys[0] if x[0]==0x28 and x[1]<16];rest=[x for x in ys[0] if x[0]!=0x28]
        for a,v in koff+rest:d+=bytes((0x52,a,v))
        for a,v in ys[1]:d+=bytes((0x53,a,v))
        for a,v in kon:d+=bytes((0x52,a,v))
        for v in p:d+=bytes((0x50,v))
        for q in dr:a,l=OFFS[q];d+=b'\x93\x00'+struct.pack('<I',a)+b'\x01'+struct.pack('<I',l)
        d+=b'\x62'
    d+=b'\x66';h_=bytearray(0x80);h_[0:4]=b'Vgm ';S_=lambda o_,v:h_.__setitem__(slice(o_,o_+4),struct.pack('<I',v))
    S_(4,len(d)+0x80-4);S_(8,0x160);S_(0xC,3579545);S_(0x18,len(ev)*735)
    if lf is not None:S_(0x1C,loop+0x80-0x1C);S_(0x20,(len(ev)-lf)*735)
    S_(0x24,60);h_[0x28:0x2A]=struct.pack('<H',9);h_[0x2A]=16;S_(0x2C,7670453);S_(0x34,0x80-0x34);open(f'res/snd/{name}.vgm','wb').write(h_+d)
assert len(calls)==6;names=['salt','lanterns','sunday','redline','title','finish']
for i,(n,c_) in enumerate(zip(names,calls)):ev,lf=make(i,*c_);vgm(n,ev,lf);print(n,'%.0f s'%(len(ev)/59.92),'loop at %.0f s'%((lf or 0)/59.92),'hits',sum(1 for e in ev if e[2]))
# ------------------------------------------------------------------ effects
def wav(n,x,p=.9):
    x=np.clip(nrm(fade(x),p)*127,-127,127).round().astype(int);w=wave.open(f'res/snd/{n}.wav','wb');w.setnchannels(1);w.setsampwidth(1);w.setframerate(SR);w.writeframes(bytes(int(v)+128 for v in x));w.close()
sq=lambda f,t:np.sign(np.sin(2*np.pi*f*t))*.5+np.sin(2*np.pi*f*t)*.5
def bell(f,l,d):t=T(l);return (np.sin(2*np.pi*f*t+1.6*np.sin(2*np.pi*f*2*t)*env(t,d*.5)))*env(t,d)
wav('fx_count',sq(523,T(.17))*env(T(.17),.09),.6);wav('fx_go',(sq(1046,T(.5))+.6*sq(784,T(.5)))*env(T(.5),.2),.7);wav('fx_move',sq(880,T(.045))*env(T(.045),.02),.45)
t=T(.2);wav('fx_ok',np.where(t<.06,sq(988,t),sq(1318,t))*env(t,.08),.55)
t=T(.5);wav('fx_hit',np.tanh(3*(lp(noise(len(t)),1500)*env(t,.10)*2.2+np.sin(2*np.pi*np.cumsum(90+130*np.exp(-t/.03))/SR)*env(t,.12))+.6*hp(noise(len(t)),2500)*env(t,.05)),1)
def loopx(x,n):y=x[:n].copy();k_=len(x)-n;w_=np.linspace(0,1,k_);y[:k_]=x[:k_]*w_+x[n:n+k_]*(1-w_);return y   # crossfaded loop
n=256*18;t=np.arange(n+900)/SR;m=np.sin(2*np.pi*np.cumsum(1180+90*np.sin(2*np.pi*23*t)+60*lp(noise(len(t)),60)*6)/SR)+.6*np.sin(2*np.pi*np.cumsum(1590+70*np.sin(2*np.pi*31*t))/SR)+.7*hp(lp(noise(len(t)),2600),900)
def wavl(nm,x,p):x=np.clip(nrm(x,p)*127,-127,127).round().astype(int);w=wave.open(f'res/snd/{nm}.wav','wb');w.setnchannels(1);w.setsampwidth(1);w.setframerate(SR);w.writeframes(bytes(int(v)+128 for v in x));w.close()
wavl('fx_skid',loopx(m,n),.42);g=lp(noise(n+900),420)*3+.5*lp(noise(n+900),1500);g*=.6+.4*np.sign(np.sin(2*np.pi*26*t));wavl('fx_rough',loopx(g,n),.6)
t=T(.42);w1=noise(len(t));y=np.zeros(len(t));z=0
for i in range(len(t)):a=1-np.exp(-2*np.pi*(500+3800*np.exp(-((t[i]-.13)/.09)**2))/SR);z+=a*(w1[i]-z);y[i]=z
wav('fx_close',y*np.exp(-((t-.15)/.10)**2)*1.5+.5*np.sin(2*np.pi*np.cumsum(500+900*t/.42)/SR)*np.exp(-((t-.2)/.08)**2),.85)
x=np.zeros(int(SR*.95))
for i,f in enumerate((784,988,1175,1568)):b_=bell(f,.55,.18);o_=int(SR*.085*i);x[o_:o_+len(b_)]+=b_[:len(x)-o_]
wav('fx_check',x,.8);wav('fx_tick',sq(1320,T(.06))*env(T(.06),.03),.5)
with open('res/sound.res','w') as f:
    f.write('XGM2 songs '+' '.join(f'"snd/{n}.vgm"' for n in('title','salt','lanterns','finish','sunday','redline'))+'\n')
    for n in('count','go','move','ok','hit','skid','rough','close','check','tick'):f.write(f'WAV fx_{n} "snd/fx_{n}.wav" XGM2 13300\n')
