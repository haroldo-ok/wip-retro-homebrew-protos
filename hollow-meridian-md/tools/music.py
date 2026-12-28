"""Soundtrack: a small sequencer that writes YM2612 + SN76489 + sampled drums as VGM (one tick = one 60 Hz frame).
Music notation: 'd5:6' = note:length in 16th steps, 'r' = rest; '|' separates bars."""
import numpy as np,struct,os,re,sys
R=13300;rs=np.random.RandomState(4)
# ------------------------------------------------------------------ drums (8-bit, 13.3 kHz)
def env(n,d): return np.exp(-np.arange(n)/R/d)
def bp(x,lo,hi):
    X=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/R);X*=1/(1+(lo/np.maximum(f,1))**4)*1/(1+(f/hi)**4);return np.fft.irfft(X,len(x))
def sweep(n,f0,f1,d): return np.sin(2*np.pi*np.cumsum(f1+(f0-f1)*np.exp(-np.arange(n)/R/d))/R)
def nm(x,p=.95): return x/np.abs(x).max()*p
def kick(n=3400): return nm(np.tanh(2.2*sweep(n,210,46,.028)*env(n,.085)+.5*rs.normal(size=n)*env(n,.004)))
def snare(n=3300): return nm(np.tanh(1.5*(.75*sweep(n,260,175,.02)*env(n,.05)+.9*bp(rs.normal(size=n),900,6200)*env(n,.075))))
def tom(f,n=3600): return nm(np.tanh(1.6*(sweep(n,f*1.9,f,.045)*env(n,.12)+.12*rs.normal(size=n)*env(n,.01))))
def clap(n=2600):
    e=np.zeros(n)
    for t in(0,.011,.023): k=int(t*R);e[k:]+=env(n-k,.007)
    e[int(.03*R):]+=.8*env(n-int(.03*R),.06);return nm(bp(rs.normal(size=n),900,4200)*e)
def crash(n=9200): return nm(bp(rs.normal(size=n),2600,6500)*env(n,.24)+.9*np.pad(kick(),(0,n-3400)))
DR={'k':kick(),'s':snare(),'c':clap(),'x':crash(),'t':tom(150),'u':tom(105),'v':tom(74)}
DN=list(DR)
for k in DR: DR[k]=np.clip(np.round(DR[k]*102+128),0,255).astype(np.uint8)
# ------------------------------------------------------------------ FM patches: alg,fb,(S1,S2,S3,S4) each DT MUL TL RS AR D1R D2R D1L RR
P={
 'bass': (4,6,(0,1,22,1,31,12,2,4,8),(0,1,10,1,31,9,2,2,9),(0,1,30,1,31,15,3,5,8),(3,1,13,1,31,8,2,2,9)),
 'slap': (0,6,(0,3,34,1,31,17,3,4,9),(0,1,30,1,31,14,2,4,9),(0,1,26,1,31,11,2,3,9),(0,1,8,1,31,8,3,2,9)),
 'grind':(3,7,(0,1,20,1,31,8,1,2,8),(1,2,34,1,31,8,1,3,8),(0,1,24,1,31,9,1,2,8),(0,1,9,1,31,6,1,1,9)),
 'saw':  (4,6,(0,1,22,0,31,5,0,1,7),(1,1,13,0,26,4,0,1,7),(0,1,27,0,31,6,0,2,7),(5,2,21,0,26,4,0,1,7)),
 'square':(4,4,(0,2,25,0,31,6,0,2,7),(0,1,13,0,28,4,0,1,7),(0,4,38,0,31,9,0,3,7),(3,1,16,0,28,4,0,1,7)),
 'brass':(4,6,(0,1,25,1,19,7,0,2,8),(2,1,13,1,22,5,0,1,8),(0,1,28,1,18,7,0,2,8),(6,1,14,1,22,5,0,1,8)),
 'guitar':(3,7,(0,1,18,0,31,5,1,1,8),(0,2,42,0,31,6,1,2,8),(0,1,24,0,31,6,1,1,8),(0,1,11,0,31,4,1,1,9)),
 'pad':  (4,4,(0,1,36,0,14,4,0,1,5),(1,1,20,0,13,3,0,1,5),(0,2,42,0,12,4,0,1,5),(5,1,20,0,13,3,0,1,5)),
 'choir':(4,3,(0,2,40,0,12,4,0,1,5),(2,1,19,0,12,3,0,1,5),(0,3,48,0,14,5,0,2,5),(6,1,19,0,12,3,0,1,5)),
 'bell': (4,2,(0,4,38,1,31,12,4,5,5),(0,1,14,1,31,9,4,4,5),(0,7,46,1,31,15,5,6,5),(3,1,16,1,31,8,4,3,5)),
 'pluck':(4,5,(0,2,26,1,31,15,5,5,8),(0,1,14,1,31,12,5,4,8),(0,1,30,1,31,16,5,5,8),(3,1,16,1,31,12,5,4,8)),
 'stab': (4,6,(0,1,24,1,31,13,4,4,8),(1,1,15,1,31,11,4,4,8),(0,2,30,1,31,14,4,5,8),(5,1,16,1,31,11,4,4,8)),
}
CAR={0:(3,),1:(3,),2:(3,),3:(3,),4:(1,3),5:(1,2,3),6:(1,2,3),7:(0,1,2,3)};OPO=(0,8,4,12)     # S1,S2,S3,S4 register offsets
NN={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
def note(s): m=re.match(r'([a-g])([#b]?)(-?\d)$',s);return NN[m[1]]+{'':0,'#':1,'b':-1}[m[2]]+12*(int(m[3])+1)
def mel(s,bars=None):
    out=[];t=0;bs=[b for b in s.split('|')]
    for b in bs:
        u=0
        for k in b.split():
            n,l=k.split(':');l=int(l)
            if n!='r': out.append((t+u,l,note(n)))
            u+=l
        assert u==16,(u,b);t+=16
    return out,len(bs)
STEM=os.environ.get('STEM','')      # mixing aid: 'fm0'..'fm4', 'psg', 'drum' render one part alone
def stem_ok(b):
    if b[0]==0x95: return STEM=='drum'
    if b[0]==0x50: return STEM=='psg'
    if not STEM.startswith('fm'): return False
    c=int(STEM[2:])
    if b[1]==0x28: return (b[2]&7)==(c if c<3 else c+1)
    return b[1]<0x30 or (b[0]-0x52)*3+(b[1]&3)==c
class Song:
    def __init__(s,spf): s.spf=spf;s.ev={};s.n=0;s.loop=None
    def w(s,f,pr,*b):
        if STEM and not stem_ok(b): return
        s.ev.setdefault(int(f),[]).append((pr,len(s.ev.get(int(f),())),bytes(b)))
    def ym(s,f,pr,port,reg,v): s.w(f,pr,0x52+port,reg,v&255)
    def patch(s,f,ch,p,pan=0xC0,pms=0):
        alg,fb,ops=P[p][0],P[p][1],P[p][2:];port,c=ch//3,ch%3
        for i,(dt,mul,tl,ks,ar,d1,d2,sl,rr) in enumerate(ops):
            o=OPO[i]+c
            for r,v in((0x30,dt<<4|mul),(0x50,ks<<6|ar),(0x60,d1),(0x70,d2),(0x80,sl<<4|rr)): s.ym(f,1,port,r+o,v)
            if i not in CAR[alg]: s.ym(f,1,port,0x40+o,tl)
        s.ym(f,1,port,0xB0+c,fb<<3|alg);s.ym(f,1,port,0xB4+c,pan|pms)
    def fm(s,ch,p,notes,t0,att=0,pan=0xC0,gate=.9,vib=True,det=0,slide=True):
        "notes: (step,len,midi[,att])"
        port,c=ch//3,ch%3;code=ch if ch<3 else ch+1;alg=P[p][0];ops=P[p][2:];last=-9
        s.patch(t0*s.spf,ch,p,pan)
        for k in notes:
            st,ln,m=k[:3];a=att+(k[3] if len(k)>3 else 0);f=int(round((t0+st)*s.spf));L=int(ln*s.spf)
            s.w(max(0,f-1),0,0x52,0x28,code)
            for i in CAR[alg]: s.ym(f,2,port,0x40+OPO[i]+c,max(0,min(127,ops[i][2]+a)))
            def fr(mm):
                hz=440*2**((mm-69)/12);b=max(0,min(7,int(np.floor(np.log2(hz/ (440*2**(-9/12))))+4)));fn=int(round(144*hz*2**(20-b)/7670454*2));fn//=1
                while fn>=2048: b+=1;fn//=2
                return b,fn+det
            def setf(ff,mm,pr=3): b,fn=fr(mm);s.ym(ff,pr,port,0xA4+c,b<<3|fn>>8);s.ym(ff,pr,port,0xA0+c,fn&255)
            setf(f,m);s.w(f,4,0x52,0x28,0xF0|code)
            if vib and L>=26:       # delayed vibrato
                for q in range(16,L-2,1): 
                    if q%2==0: setf(f+q,m+.17*min(1,(q-14)/14)*np.sin((q-16)*2*np.pi/11))
            s.w(f+max(2,int(L*gate)-1),0,0x52,0x28,code)
    def psg(s,ch,notes,t0,vol=9,dec=1.2,sus=0,gate=1):
        for k in notes:
            st,ln,m=k[:3];f=int(round((t0+st)*s.spf));L=int(ln*s.spf);n=int(round(3579545/32/(440*2**((m-69)/12))))
            while n>1023: n//=2
            s.w(f,3,0x50,0x80|ch<<5|n&15);s.w(f,3,0x50,n>>4&63);lv=-1
            for q in range(max(1,int(L*gate))):
                v=int(round(max(sus,vol-q/dec)))
                if v!=lv: s.w(f+q,4,0x50,0x90|ch<<5|15-v);lv=v
            if lv>0: s.w(f+max(1,int(L*gate)),2,0x50,0x9F|ch<<5)
    def hat(s,pat,t0,vol=7):
        for i,c in enumerate(pat):
            if c in '.': continue
            f=int(round((t0+i)*s.spf));v,d=(vol,1.0) if c=='h' else (vol-3,1.0) if c=='-' else (vol,3.2);s.w(f,3,0x50,0xE4);q=0
            while v-q/d>0: s.w(f+q,4,0x50,0xF0|15-int(v-q/d));q+=1
            s.w(f+q,4,0x50,0xFF)
    def drum(s,pat,t0):
        for i,c in enumerate(pat):
            if c!='.' and c!=' ': s.w(int(round((t0+i)*s.spf)),5,0x95,0,*struct.pack('<H',DN.index(c)),0)
    def save(s,name,steps,loop=None):
        F=int(round(steps*s.spf));lf=int(round(loop*s.spf)) if loop is not None else None;d=bytearray();sh={}
        for i,k in enumerate(DN): b=DR[k].tobytes();d+=b'\x67\x66\x00'+struct.pack('<I',len(b))+b
        d+=bytes([0x90,0,2,0,0x2A])+bytes([0x91,0,0,1,0])+bytes([0x92,0])+struct.pack('<I',R)
        for r,v in((0x22,0),(0x27,0),(0x2B,0x80)): d+=bytes([0x52,r,v])
        for c in(0x9F,0xBF,0xDF,0xFF): d+=bytes([0x50,c])
        lo=0
        for f in range(F):
            if f==lf: lo=len(d);sh={}
            last={};L=sorted(s.ev.get(f,()),key=lambda e:(e[0],e[1]))
            for pr,_,b in L:
                if b[0] in(0x52,0x53) and b[1]!=0x28:
                    k=(b[0],b[1])
                    if not 0xA0<=b[1]<0xB0:
                        if sh.get(k)==b[2]: continue
                        sh[k]=b[2]
                d+=b
            d.append(0x62)
        d.append(0x66);h=bytearray(0x100);h[:4]=b'Vgm ';struct.pack_into('<I',h,8,0x171);struct.pack_into('<I',h,0xC,3579545);struct.pack_into('<I',h,0x18,F*735)
        if lf is not None: struct.pack_into('<I',h,0x1C,0x100+lo-0x1C);struct.pack_into('<I',h,0x20,(F-lf)*735)
        struct.pack_into('<I',h,0x24,60);struct.pack_into('<H',h,0x28,9);h[0x2A]=16;struct.pack_into('<I',h,0x2C,7670454);struct.pack_into('<I',h,0x34,0x100-0x34);struct.pack_into('<I',h,4,0x100+len(d)-4)
        os.makedirs(OUT,exist_ok=True);open(f'{OUT}/{name}.vgm','wb').write(h+d);print(name,'%.1fs'%(F/60),'loop',lf and '%.1fs'%(lf/60),len(d)//1024,'KB')
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../res/music')
# ------------------------------------------------------------------ arranging
QU={'':(0,4,7),'m':(0,3,7),'7':(0,4,10),'m7':(0,3,10),'M7':(0,4,11),'5':(0,7,12),'s':(0,5,7)}
def ch(c): m=re.match(r'([A-G][#b]?)(.*)$',c);r=note(m[1][0].lower()+m[1][1:]+'2');return r,QU[m[2]]        # root in octave 2
BS={ # (step,len,semitone)
 'orig':[(0,3,0),(3,3,0),(6,2,0),(8,3,0),(11,2,0),(13,2,12),(15,1,12)],
 'oct':[(i,2,12 if i%4==2 else 0) for i in range(0,16,2)],
 'gallop':[(i,1.0,0) for i in(0,2,3,4,6,7,8,10,11,12,14)]+[(15,1,7)],
 'pump':[(i,1.4,0) for i in range(0,16,2)],
 'roll':[(0,3,0),(3,1,0),(4,2,12),(6,2,0),(8,2,0),(10,1,10),(11,1,12),(12,2,0),(14,2,7)],
 'indus':[(0,2,0),(2,1,0),(4,2,0),(7,1,0),(8,2,0),(10,1,1),(11,1,0),(12,2,12),(14,2,0)],
 'long':[(0,8,0),(8,6,0),(14,2,7)],'hold':[(0,15,0)]}
AR={'up':(0,1,2,3,2,1,2,3,4,3,2,3,2,1,2,1),'orig':(0,None,1,None,2,None,1,None,0,None,2,None,3,None,2,None),'wide':(0,2,4,2,1,3,5,3,0,2,4,2,1,3,4,5),'gate':(0,0,None,1,1,None,2,2,None,1,1,None,3,None,2,None),'off':(None,None,2,None)*4}
def arr(name,spf,ch_i,ch_a,ch_b,A,B,lead,lead2,bass,bst,bst2,padp,arp,dA,dB,hats,fillb='s..ss.tt.uu.vvvv',harm=3,echo=3,loop=True,extra=None,oct2=0):
    S=Song(spf);t=0;mA,nA=mel(A);mB,nB=mel(B)
    def sect(chs,melody,lp,style,dr,hat,padv,arpon,bv=0,ec=True,first=False,har=False,lv=0):
        nonlocal t
        n=len(chs)*16
        for i,c in enumerate(chs):
            r,q=ch(c);T=t+i*16;b0=r-12 if r-12>=28 else r
            S.fm(1,bass,[(a,l,b0+12*(b0<33)+x) for a,l,x in BS[style]],T,att=bv,vib=False,gate=.88,)
            hi=[r+24+x for x in q];hi=[x-12 if x>67 else x for x in hi]
            if padp in('pad','choir'): S.fm(2,padp,[(0,16,hi[1])],T,att=padv-8,pan=0x80,gate=.98,vib=False);S.fm(3,padp,[(0,16,hi[2])],T,att=padv-8,pan=0x40,gate=.98,vib=False)
            else:
                st=[(0,3),(3,3),(6,2),(10,2),(12,3)] if padp!='guitar' else [(0,3),(3,1),(4,2),(6,4),(10,2),(12,4)]
                S.fm(2,padp,[(a,l,hi[0]) for a,l in st],T,att=padv-8,pan=0x80,gate=.75,vib=False);S.fm(3,padp,[(a,l,hi[2]) for a,l in st],T,att=padv-8,pan=0x40,gate=.75,vib=False)
            if arpon:
                pool=[r+36+x for x in q]+[r+48+x for x in q];ap=AR[arp];an=[(k,1,pool[x]) for k,x in enumerate(ap) if x is not None]
                S.psg(0,an,T,vol=10,dec=1.5);S.psg(1,[(k+2 if k+2<16 else k-14,1,m) for k,_,m in an],T,vol=6,dec=1.5)
            last=i==len(chs)-1
            if dr:
                pt=dr[i%len(dr)];pt=(fillb if last else pt);pt=('x'+pt[1:]) if (first and i==0) else pt;S.drum(pt,T);S.hat(hat,T)
        if melody:
            S.fm(0,lp,melody,t,att=lv+2);
            if har: S.fm(4,lp,[(a,l,m-HM(m,chs[int(a)//16])) for a,l,m in melody],t,att=lv+9,pan=0x80)
            elif ec: S.fm(4,lp,[(a+echo,l*.8,m) for a,l,m in melody if a+echo+l<=n],t,att=lv+14,pan=0x40,det=2)
        t+=n
    def HM(m,c):
        r,q=ch(c);sc=[(r+x)%12 for x in q];d=3
        while (m-d)%12 not in sc: d+=1
        return d
    sect(ch_i,None,None,bst,None,None,4,True,bv=4)
    for _ in range(0): pass
    L=t
    sect(ch_a,mA,lead,bst,dA,hats[0],6,True,first=True)
    sect(ch_a,mA,lead,bst,dA,hats[1],5,True,har=True)
    sect(ch_b,mB,lead2,bst2,dB,hats[1],3,True,first=True)
    # breakdown: pads, arpeggio, soft lead fragment, then back in
    q=len(ch_i);sect(ch_i,[(a,l,m-12*0) for a,l,m in mA if a<16*q and a%8==0] ,'bell','hold',None,None,2,True,bv=6,lv=4)
    sect(ch_a,mA,lead2,bst2,dB,hats[1],5,True,first=True,har=True)
    S.save(name,t,L if loop else None)
rock=['k..kk...s..k..k.'.replace('kk','k.'),'k..k..k.s.k...k.'];rock=['k..k....s.k...k.','k..k..k.s.k...s.']
four=['k...s...k...s...','k...s...k...s.k.'];syn=['k...c...k...c...','k...c...k.k.c...'];ind=['k.kt..s.k.k.s.t.','k.ku..s.k.v.s.ss'];fast=['k.s.k.s.k.s.kks.','k.s.k.s.k.s.k.ss']
H1='h.-.h.-.h.-.h.-.';H2='h-h-h-h-h-h-h-o.';H3='..o...o...o...o.';H4='h-hoh-hoh-hoh-ho'
def title_lead():
    L=[17,0,0,20,0,0,24,0,22,0,20,0,19,0,17,0, 15,0,0,17,0,0,20,0,24,0,0,0,22,0,0,0,25,0,0,24,0,0,20,0,17,0,20,0,22,0,24,0, 27,0,0,24,0,0,22,0,19,0,0,0,15,0,19,0]
    L=L+L[:32]+[29,0,0,27,0,0,25,0,24,0,22,0,20,0,17,0, 27,0,0,24,0,0,22,0,24,0,0,0,0,0,0,0]
    nn=['c','c#','d','eb','e','f','f#','g','ab','a','bb','b'];o=[];i=0
    while i<128:
        j=i+1
        while j%16 and j<128 and not L[j]: j+=1
        m=L[i]+45+12;o.append(('|' if i%16==0 and i else '')+f"{nn[m%12]}{m//12-1}:{j-i}");i=j
    return ' '.join(o).replace(' |','|')
if __name__=='__main__':
    arr('title',7,['Dm','Dm','Bb','C'],['Dm','Dm','Bb','C','Dm','Am','Bb','C'],['Bb','C','Dm','Dm','Gm','C','F','A'],title_lead(),
     'd5:6 c5:2 bb4:4 f4:4|e5:6 d5:2 c5:4 g4:4|f5:6 e5:2 d5:4 a4:4|a4:2 d5:2 f5:4 e5:4 d5:4|g5:6 f5:2 d5:4 bb4:4|e5:4 g5:4 c5:4 e5:4|a5:8 g5:4 f5:4|e5:8 c#5:4 a4:4',
     'saw','brass','bass','orig','oct','pad','up',rock,four,(H1,H2))
    arr('sector1',6,['Em','Em','C','D'],['Em','Em','C','D','Em','Em','C','B'],['Am','Am','Em','Em','C','D','B','B'],
     'r:2 b4:2 e5:4 d5:2 e5:4 g5:2|f#5:4 d5:2 b4:6 a4:2 b4:2|c5:6 e5:2 g5:4 f#5:2 e5:2|d5:6 f#5:2 a5:8|b5:6 a5:2 g5:4 e5:4|g5:2 a5:2 b5:4 g5:4 e5:4|c6:6 b5:2 a5:4 g5:4|f#5:8 d#5:4 b4:4',
     'a4:4 c5:4 e5:6 d5:2|c5:4 b4:4 a4:8|g4:4 b4:4 e5:6 f#5:2|g5:4 f#5:4 e5:8|e5:4 g5:4 c6:6 b5:2|a5:4 g5:4 f#5:4 d5:4|d#5:8 f#5:8|b5:12 r:4',
     'saw','square','grind','gallop','pump','guitar','orig',rock,rock,(H1,H2))
    arr('sector2',7,['Am7','G','FM7','Em7'],['Am7','G','FM7','Em7','Am7','G','FM7','Em7'],['F','G','Am','Am','Dm','Em','F','G'],
     'e5:8 a5:8|g5:6 d5:2 b4:8|c5:4 e5:4 a5:4 g5:4|e5:12 d5:4|c5:6 d5:2 e5:8|d5:4 g5:4 b5:8|a5:6 g5:2 f5:4 e5:4|e5:16',
     'a5:4 c6:8 b5:4|g5:4 b5:8 a5:4|e5:8 c5:4 e5:4|a5:16|f5:4 a5:4 d6:8|b5:4 g5:4 e5:8|c6:4 a5:4 f5:4 a5:4|b5:8 g5:8',
     'bell','square','bass','oct','roll','choir','wide',syn,four,(H3,H4))
    arr('sector3',6,['Dm','Eb','Dm','Eb'],['Dm','Eb','Dm','Eb','Dm','C','Bb','A'],['Gm','Gm','Dm','Dm','Eb','F','Gm','A'],
     'd5:2 d5:2 r:2 eb5:2 d5:2 r:2 c5:2 d5:2|eb5:2 eb5:2 r:2 g5:2 f5:2 eb5:2 d5:2 c5:2|d5:2 d5:2 r:2 eb5:2 d5:2 r:2 a5:2 g5:2|eb5:4 g5:4 bb5:8|d5:2 f5:2 a5:4 g5:2 f5:2 e5:4|e5:2 g5:2 c6:4 bb5:2 g5:2 e5:4|d5:6 c5:2 bb4:4 f4:4|a4:4 c#5:4 e5:4 g5:4',
     'g5:6 f5:2 d5:4 bb4:4|c5:4 d5:4 g4:8|f5:6 e5:2 d5:4 a4:4|bb4:4 a4:4 d4:8|eb5:6 d5:2 bb4:4 g4:4|f5:6 eb5:2 c5:4 a4:4|g5:4 a5:4 bb5:4 d6:4|c#6:8 a5:8',
     'square','brass','slap','indus','pump','stab','gate',ind,rock,(H4,H2))
    arr('sector4',7,['E','F','E','F'],['E','F','E','F','Am','G','F','E'],['Am','Dm','G','C','F','Dm','E','E7'],
     'e5:4 f5:2 g#5:2 a5:4 g#5:2 f5:2|f5:6 e5:2 c5:4 a4:4|g#4:4 b4:4 e5:4 d5:2 e5:2|f5:4 a5:4 c6:4 b5:2 a5:2|a5:6 b5:2 c6:4 a5:4|b5:6 a5:2 g5:4 d5:4|a5:4 g5:2 f5:2 e5:4 c5:4|e5:12 r:4',
     'c5:4 e5:4 a5:8|f5:4 a5:4 d6:8|b5:4 d6:4 g5:8|e5:4 g5:4 c6:8|a5:4 c6:4 f5:8|d5:4 f5:4 a5:4 d6:4|e6:4 d6:2 c6:2 b5:4 a5:4|g#5:12 r:4',
     'brass','saw','slap','roll','oct','stab','up',['k..k..t.s..kt.u.','k..k..t.s.tkuuv.'],rock,(H1,H2))
    arr('sector5',7,['Cm','Ab','Eb','Bb'],['Cm','Ab','Eb','Bb','Cm','Ab','Eb','Bb'],['Fm','Gm','Ab','Bb','Cm','Bb','Ab','G'],
     'g5:6 f5:2 eb5:8|c5:4 eb5:4 g5:6 ab5:2|g5:6 eb5:2 bb4:8|d5:4 f5:4 bb5:4 ab5:4|g5:4 c6:8 bb5:4|ab5:4 g5:4 eb5:4 c5:4|eb5:6 f5:2 g5:8|f5:12 d5:4',
     'ab5:6 g5:2 f5:4 c5:4|bb5:6 ab5:2 g5:4 d5:4|c6:6 bb5:2 ab5:4 eb5:4|d6:6 c6:2 bb5:4 f5:4|eb6:8 d6:4 c6:4|bb5:8 f5:4 d5:4|c6:4 ab5:4 eb5:4 c5:4|b4:4 d5:4 g5:8',
     'saw','bell','bass','oct','oct','pad','wide',syn,syn,(H3,H4))
    arr('sector6',6,['F#m','D','E','C#'],['F#m','D','E','C#','F#m','D','E','C#'],['Bm','C#m','D','E','F#m','E','D','C#'],
     'c#5:4 f#5:4 a5:6 g#5:2|f#5:4 d5:4 a4:8|b4:4 e5:4 g#5:6 f#5:2|f5:8 c#5:8|f#5:4 a5:4 c#6:6 b5:2|a5:4 f#5:4 d6:8|e6:6 d6:2 b5:4 g#5:4|c#6:12 r:4',
     'd6:6 c#6:2 b5:4 f#5:4|e6:6 c#6:2 g#5:8|f#5:4 a5:4 d6:8|g#5:4 b5:4 e6:8|f#6:6 e6:2 c#6:4 a5:4|b5:4 e6:4 g#5:8|a5:4 f#5:4 d5:4 f#5:4|f5:8 g#5:8',
     'brass','saw','grind','gallop','oct','guitar','up',rock,four,(H1,H2))
    arr('boss',5,['Am','Am','Bb','Bb'],['Am','Am','Bb','Bb','Am','Am','F','E'],['Dm','Dm','Am','Am','F','G','E','E'],
     'a4:2 a4:2 c5:2 a4:2 eb5:2 d5:2 c5:2 a4:2|a4:2 a4:2 c5:2 d5:2 eb5:4 e5:4|bb4:2 bb4:2 d5:2 bb4:2 f5:2 e5:2 d5:2 bb4:2|f5:4 ab5:4 bb5:8|a5:6 g5:2 e5:4 c5:4|d5:4 eb5:4 e5:8|f5:4 a5:4 c6:4 a5:4|g#5:8 b5:8',
     'd6:6 c6:2 a5:4 f5:4|a5:2 f5:2 d5:4 f5:8|c6:6 b5:2 a5:4 e5:4|g5:2 e5:2 c5:4 e5:8|f5:4 a5:4 c6:8|g5:4 b5:4 d6:8|e6:4 d6:4 b5:4 g#5:4|e5:4 g#5:4 b5:4 e6:4',
     'brass','saw','grind','gallop','gallop','guitar','gate',fast,fast,(H1,H2),fillb='s.s.ssttttuuvvvv')
    arr('ending',8,['D','A','Bm','G'],['D','A','Bm','G','D','A','G','A'],['G','A','F#m','Bm','Em','A','D','D'],
     'f#5:6 e5:2 d5:4 a4:4|e5:6 c#5:2 a4:8|d5:4 f#5:4 b5:6 a5:2|g5:8 b5:4 d6:4|a5:6 g5:2 f#5:4 d5:4|e5:4 a5:4 c#6:8|b5:4 d6:4 g5:4 b5:4|a5:16',
     'b5:6 a5:2 g5:4 d5:4|c#6:6 b5:2 a5:4 e5:4|a5:4 c#6:4 f#5:8|b5:4 d6:4 f#6:8|e6:6 d6:2 b5:4 g5:4|c#6:4 a5:4 e5:4 c#6:4|d6:16|a5:4 f#5:4 d5:8',
     'brass','bell','bass','oct','roll','pad','wide',four,rock,(H1,H2))
    # one-shot jingles
    def jingle(name,spf,parts,steps,drums):
        S=Song(spf)
        for c,p,s,att,pan in parts: n,_=mel(s);S.fm(c,p,n,0,att=att,pan=pan)
        S.drum(drums,0);S.save(name,steps,None)
    jingle('clear',6,[(0,'brass','d5:2 d5:1 d5:1 g5:4 f5:2 g5:2 a5:4|d6:12 r:4',0,0xC0),(4,'brass','a4:2 a4:1 a4:1 d5:4 c5:2 d5:2 f5:4|f#5:12 r:4',6,0x80),(1,'bass','d3:2 d3:2 bb2:4 bb2:4 c3:4|d3:12 r:4',0,0xC0),(2,'pad','f4:4 d4:4 d4:4 e4:4|f#4:12 r:4',0,0x80),(3,'pad','a4:4 bb4:4 bb4:4 c5:4|a4:12 r:4',0,0x40)],36,'k.kkk...s.s.ssssx')
    jingle('over',8,[(0,'saw','a5:4 g5:4 f5:4 e5:4|d5:6 c5:2 a4:8|bb4:4 a4:4 g4:4 e4:4|d4:14 r:2',2,0xC0),(4,'choir','f5:4 e5:4 d5:4 c5:4|a4:16|g4:8 c#4:8|a3:14 r:2',2,0x80),(1,'bass','d3:8 c3:8|bb2:16|g2:8 a2:8|d2:14 r:2',0,0xC0),(2,'pad','f4:8 e4:8|d4:16|d4:8 c#4:8|f4:14 r:2',0,0x80),(3,'pad','a4:8 g4:8|f4:16|bb4:8 a4:8|a4:14 r:2',0,0x40)],68,'x.......v.......u.......v.......v...u...v...v...x')
