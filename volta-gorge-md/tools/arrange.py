"""Song engine: sections -> per-frame YM2612 / PSG / PCM-drum events for the 68000 player.
Stream: n, then n * (type,a,b): 0,1 = YM port write, 2 = PSG byte, 3 = drums (a = velocities, b = ids); 0x80|k = wait k frames; 0xFF hi lo = loop."""
import re,sys,os
# ---- instruments: algorithm, feedback, ops 1..4 as (mul, detune, TL, AR, D1R, D2R, SL, RR)
P={
 'saw':  (4,6,[(1,3,26,31,6,1,1,6),(1,3,15,31,5,1,2,7),(1,7,30,31,6,1,1,6),(1,7,16,31,5,1,2,7)]),
 'brass':(4,5,[(1,1,28,17,7,1,2,6),(1,1,14,20,4,0,1,7),(1,5,30,16,7,1,2,6),(2,5,24,20,5,0,2,7)]),
 'square':(4,0,[(2,0,30,31,4,0,1,6),(1,0,18,31,5,1,2,7),(2,3,33,31,4,0,1,6),(1,3,21,31,5,1,2,7)]),
 'guitar':(4,7,[(1,2,16,31,5,1,1,6),(1,2,16,31,4,1,1,8),(3,6,28,31,7,2,2,6),(1,6,18,31,4,1,1,8)]),
 'flute':(4,2,[(2,0,42,20,6,0,2,6),(1,0,17,18,3,0,1,7),(1,0,44,20,6,0,2,6),(2,0,27,18,6,0,2,7)]),
 'epiano':(4,3,[(14,0,48,31,14,4,5,6),(1,3,17,31,8,5,3,6),(1,0,36,31,8,3,3,5),(1,7,17,31,8,5,3,6)]),
 'bell': (4,2,[(7,1,38,31,10,4,3,4),(2,1,20,31,9,5,3,4),(3,5,42,31,11,5,3,4),(1,5,18,31,8,4,3,4)]),
 'pluck':(4,4,[(3,1,36,31,14,6,5,7),(1,1,17,31,12,7,4,7),(1,5,32,31,13,5,4,7),(2,5,24,31,13,8,4,7)]),
 'strings':(4,3,[(1,2,37,15,5,0,1,4),(1,2,20,13,3,0,0,5),(2,6,42,14,5,0,1,4),(1,6,21,12,3,0,0,5)]),
 'stab': (4,6,[(1,2,27,31,10,3,3,7),(1,2,18,31,9,5,3,8),(2,6,32,31,11,3,3,7),(1,6,19,31,9,5,3,8)]),
 'pick': (4,5,[(1,0,24,31,12,4,4,7),(1,0,9,31,7,3,2,8),(5,0,40,31,17,8,6,7),(0,0,17,31,7,3,2,8)]),
 'slap': (4,6,[(1,0,17,31,15,5,4,7),(1,0,9,31,9,4,3,9),(6,0,32,31,18,8,7,8),(1,0,15,31,10,5,3,9)]),
 'synbass':(4,6,[(1,0,20,31,11,3,3,7),(1,0,10,31,6,2,2,9),(0,3,26,31,9,2,3,7),(0,3,15,31,6,2,2,9)]),
}
CAR={4:(1,3),5:(1,2,3),6:(1,2,3),7:(0,1,2,3)}
SLOT=(0,8,4,12)                                   # logical op 1..4 -> register offset
KEY=(0,1,2,4,5,6)
def fnum(n,cents=0):
    f=440*2**((n-69+cents/100)/12);b=max(0,min(7,int(n)//12-1));return int(round(f*(1<<20)*144/7670454/2**(b-1))),b
def psg(n):return max(1,min(1023,round(3579545/(32*440*2**((n-69)/12)))))
PC=dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)
def chord(s):
    m=re.match(r'([A-G])([#b]?)(.*)',s);r=(PC[m[1]]+{'#':1,'b':-1,'':0}[m[2]])%12
    return r,{'':(0,4,7),'m':(0,3,7),'7':(0,4,7,10),'m7':(0,3,7,10),'M7':(0,4,7,11),'sus':(0,5,7),'5':(0,7),'m9':(0,3,10,14),'dim':(0,3,6)}[m[3]]
def voice3(ch,prev,centre=60):
    """three-note voicing that moves as little as possible from the last one"""
    r,q=ch;pcs=[(r+i)%12 for i in q];
    if len(pcs)==2:pcs=pcs+[pcs[0]]
    if len(pcs)==4:pcs=[pcs[0],pcs[1],pcs[3]] if q[1]!=0 else pcs[:3]
    best=None
    import itertools
    for o in itertools.product(range(3,7),repeat=3):
        v=sorted(p+12*k for p,k in zip(pcs,o))
        if v[0]<centre-9 or v[2]>centre+15 or v[1]-v[0]<3 or v[2]-v[1]<3:continue
        c=sum(abs(a-b) for a,b in zip(v,prev)) if prev else sum(abs(a-centre-2) for a in v)
        c+=.2*abs(sum(v)/3-centre-1)
        if best is None or c<best[0]:best=(c,v)
    return best[1]
def under(n,ch):
    """harmony: nearest chord tone at least a third below"""
    pcs={(ch[0]+i)%12 for i in ch[1]}
    for k in range(n-3,n-13,-1):
        if k%12 in pcs:return k
    return n-12
DR=dict(k=1,s=2,h=3,o=4,c=5,p=6,T=7,t=8,f=9)       # kick snare hat open crash clap tom-hi tom-mid tom-floor
VEL={'X':15,'x':12,'o':7,'.':0}
class Song:
    def __init__(s,step):s.step=step if isinstance(step,(list,tuple)) else [step];s.sec=[];s.warn=[]
    def add(s,chords,mel=None,**k):s.sec.append(dict(k,chords=[[chord(x) for x in b.split('/')] for b in chords.split()],mel=mel));return s
    def render(s,name='',base=0):
        ev={};off=base
        def at(f,*e):ev.setdefault(f,[]).append(e)
        total=0;starts=[]
        for c in s.sec:starts.append(total);total+=sum(s.step[i%len(s.step)] for i in range(16*len(c['chords'])))
        state={'inst':[None]*6,'tl':[None]*6}
        def patch(f,ch,nm,pan):
            if state['inst'][ch]==(nm,pan):return
            state['inst'][ch]=(nm,pan);alg,fb,ops=P[nm];p,c=ch//3,ch%3
            at(f,p,0xB0+c,alg|fb<<3);at(f,p,0xB4+c,pan)
            for i,(mul,dt,tl,ar,d1,d2,sl,rr) in enumerate(ops):
                o=SLOT[i]+c
                for r,v in((0x30,dt<<4|mul),(0x40,tl if i not in CAR[alg] else 127),(0x50,ar|(0x40 if ar>20 else 0)),(0x60,d1),(0x70,d2),(0x80,sl<<4|rr),(0x90,0)):at(f,p,r+o,v)
            state['tl'][ch]=None
        def vol(f,ch,nm,a):
            a=max(-14,min(60,a+off))
            if state['tl'][ch]==a:return
            state['tl'][ch]=a;alg,_,ops=P[nm]
            for i in CAR[alg]:at(f,ch//3,0x40+SLOT[i]+ch%3,max(0,min(127,ops[i][2]+a)))
        def koff(f,ch):at(f,0,0x28,KEY[ch])
        def freq(f,ch,n,cents=0):
            a,b=fnum(n,cents);p,c=ch//3,ch%3;at(f,p,0xA4+c,b<<3|a>>8);at(f,p,0xA0+c,a&255)
        def kon(f,ch,nm,n,att,scoop=False):
            koff(f,ch);vol(f,ch,nm,att)
            freq(f,ch,n,-70 if scoop else 0);at(f,0,0x28,0xF0|KEY[ch])
            if scoop:freq(f+1,ch,n,-35);freq(f+2,ch,n)
        def fms(f,ch,pan,v):at(f,ch//3,0xB4+ch%3,pan|v)
        PAN=[0xC0,0xC0,0xC0,0x80,0xC0,0x40]
        prev=None;psgv=[None]*3;SW=3                       # frames kept clear before a section for patch changes
        def pv(f,ch,v):at(f,2,0,0x90|ch<<5|min(15,v))
        for si,c in enumerate(s.sec):
            t0=starts[si];n=len(c['chords'])*16
            T=[t0]
            for i in range(n):T.append(T[-1]+s.step[i%len(s.step)])
            end=T[-1];lead=c.get('lead','saw');bass=c.get('bassi','synbass');comp=c.get('compi','strings');har=c.get('har','echo');hi=c.get('hari',lead)
            # patches for this section go out just before it (the first ones at the end of the loop, and once up front)
            ins=[(lead,0xC0),(hi,0x80 if har=='echo' else 0xC0),(bass,0xC0),(comp,0x80),(comp,0xC0),(comp,0x40)]
            fs=(t0-SW) if si else -SW
            for ch,(nm,pan) in enumerate(ins):
                patch(fs+ch//2,ch,nm,pan)
            lv=c.get('lv',0);last=end-SW
            def ch_at(i):b=c['chords'][i//16];return b[(i%16)*len(b)//16]
            # ---- melody
            mel=' '.join(c['mel']).split() if c['mel'] else ['.']*n
            assert len(mel)==n,(name,si,len(mel),n)
            ctr=' '.join(c['ctr']).split() if c.get('ctr') else None
            if ctr:assert len(ctr)==n,(name,si,'ctr',len(ctr))
            def line(tok,ch,nm,att,delay=0,harm=False,scoop=False,vib=True,pan=0xC0):
                i=0
                while i<n:
                    t=tok[i]
                    if t in '.-':i+=1;continue
                    j=i+1
                    while j<n and tok[j]=='-':j+=1
                    note=int(t);L=j-i;C=ch_at(i)
                    if harm:note=under(note,C)
                    elif L>=3 or i%8==0 and L>=2:
                        pcs={(C[0]+q)%12 for q in C[1]}
                        if note%12 not in pcs and any((note-q)%12 in(1,11) for q in pcs) and L>=3 and ch==0:s.warn.append('%s sec %d bar %d step %d note %d'%(name,si,i//16,i%16,note))
                    a=T[i]+delay;z=T[j]+delay-(2 if L>1 else 1)
                    if a<last-3:
                        kon(a,ch,nm,note,att+(0 if i%4==0 else 2 if i%2==0 else 4),scoop and L>=4)
                        z=min(z,last)
                        if vib and z-a>20:fms(a+14,ch,pan,2);fms(z,ch,pan,0)
                        koff(max(a+2,z),ch)
                    i=j
            if c['mel']:
                line(mel,0,lead,lv,scoop=c.get('scoop',False))
                if har=='echo':line(mel,1,hi,lv+9,delay=T[3]-T[0],vib=False)
                elif har=='third':line(mel,1,hi,lv+6,harm=True)
                elif har=='octave':line([str(int(x)-12) if x not in '.-' else x for x in mel],1,hi,lv+5)
            if ctr:line(ctr,1,hi,lv+c.get('ctrv',5))
            # ---- bass
            bp=c.get('bass')
            if bp:
                bp=bp if isinstance(bp,list) else [bp];tok=''.join(bp[k%len(bp)] for k in range(n//16));i=0
                while i<n:
                    t=tok[i]
                    if t in '.-':i+=1;continue
                    j=i+1
                    while j<n and tok[j]=='-':j+=1
                    r,q=ch_at(i);root=28+(r-4)%12;nr=ch_at(min(n-1,(i//16+1)*16))[0];nxt=28+(nr-4)%12
                    note={'0':root,'8':root+12,'5':root+7 if 7 in q else root+q[-1],'3':root+q[1],'7':root+10,'a':nxt-1 if nxt>28 else nxt+1,'4':root+5}[t]
                    a=T[i];z=min(T[j]-1,last)
                    if a<last-2:kon(a,2,bass,note,c.get('bv',0)+(0 if i%4==0 else 3));koff(max(a+1,z),2)
                    i=j
            # ---- chords on FM 4-6
            style=c.get('comp','pad');cv=c.get('cv',0)-2
            if style=='pad':
                i=0
                while i<n:
                    C=ch_at(i);j=i+1
                    while j<n and ch_at(j)==C and j%16:j+=1
                    v=voice3(C,prev,c.get('centre',60));held=prev==v and i%64
                    for k in range(3):
                        if prev and i and not held:koff(T[i],3+k)
                        if not held:kon(T[i],3+k,comp,v[k],cv)
                    prev=v;i=j
                for k in range(3):koff(last,3+k)
            elif style=='arp':
                pat=c.get('arp','0123')*16
                for i in range(0,n,c.get('rate',1)):
                    v=voice3(ch_at(i),prev,c.get('centre',64));prev=v;q=v+[v[0]+12,v[1]+12,v[2]+12];k=int(pat[i//c.get('rate',1)%len(c.get('arp','0123'))]);ch=3+(i//c.get('rate',1))%3
                    if T[i]<last-2:kon(T[i],ch,comp,q[k],cv+(0 if i%4==0 else 4));koff(min(last,T[min(n,i+3*c.get('rate',1))]-1),ch)
            elif style:                                   # rhythm pattern, 'x' short 'X' accent '-' hold
                pats=style if isinstance(style,list) else [style];tok=''.join(pats[k%len(pats)] for k in range(n//16));i=0
                while i<n:
                    if tok[i] in '.-':i+=1;continue
                    j=i+1
                    while j<n and tok[j]=='-':j+=1
                    v=voice3(ch_at(i),prev,c.get('centre',60));prev=v
                    for k in range(3):
                        if T[i]<last-2:kon(T[i],3+k,comp,v[k],cv+(0 if tok[i]=='X' else 5));koff(max(T[i]+2,min(last,T[j]-2)),3+k)
                    i=j
            # ---- PSG: two plucked voices plus a noise shaker
            sp=c.get('psg')
            if sp:
                va=max(3,c.get('pv',6)-2)
                for i in range(n):
                    t=sp[i%len(sp)]
                    if t=='.':continue
                    C=ch_at(i);pcs=sorted(72+(C[0]+q)%12 for q in C[1]);q=pcs+[x+12 for x in pcs];note=q[int(t)%len(q)]+c.get('po',0);w=i%2;tn=psg(note);f=T[i]
                    if f>=last-2:continue
                    at(f,2,0,0x80|w<<5|tn&15);at(f,2,0,tn>>4);pv(f,w,va+(0 if i%4==0 else 1));pv(f+3,w,va+2);pv(f+6,w,va+4);
                    e=T[min(n,i+2)]-1
                    if e>f+6:pv(min(e,last),w,15)
                    elif True:pv(min(f+9,last),w,15)
            else:
                pv(t0,0,15);pv(t0,1,15)
            sh=c.get('shake')
            if sh:
                at(t0,2,0,0xE4)
                for i in range(n):
                    t=sh[i%len(sh)];f=T[i]
                    if t=='.' or f>=last:continue
                    v={'x':8,'X':6,'o':10}[t];at(f,2,0,0xF0|v);at(f+1,2,0,0xF0|v+2);at(f+2,2,0,0xF0|min(15,v+4));at(f+3,2,0,0xFF)
            # ---- PCM kit: up to two hits a frame
            dr=c.get('drums')
            if dr:
                bars=dr if isinstance(dr,list) else [dr];nb=n//16
                for b in range(nb):
                    d=dict(bars[b%len(bars)])
                    if b==nb-1 and c.get('fill'):d=dict(c['fill'])
                    if b==0 and c.get('crash',True):d['c']='X'+'.'*15
                    for i in range(16):
                        h=[(DR[l],VEL[p[i]]) for l,p in d.items() if p[i]!='.']
                        pr={5:0,1:1,2:2,6:3,7:3,8:3,9:3,4:4,3:5};h=sorted(h,key=lambda x:pr[x[0]])[:2]
                        if h:
                            h+=[(0,0)]*(2-len(h));at(T[b*16+i],3,h[0][1]|h[1][1]<<4,h[0][0]|h[1][0]<<4)
        # ---- serialise. Negative frames = one-time setup; the same patch writes recur at the end of the loop
        for f in sorted(k for k in ev if k<0):ev.setdefault(total+f,[]).extend(ev[f])
        def order(l):                                   # key-offs, then patches/volumes/pitch, then key-ons
            return sorted(l,key=lambda e:0 if e[0]==0 and e[1]==0x28 and e[2]<16 else 2 if e[0]==0 and e[1]==0x28 else 1)
        solo=os.environ.get('SOLO')                     # stems for tests/mix.py: lead harm bass comp psg drums
        if solo:
            ch={'lead':[0],'harm':[1],'bass':[2],'comp':[4,5,6]}.get(solo,[])
            for f in ev:ev[f]=[e for e in ev[f] if not(e[0]==0 and e[1]==0x28 and e[2]>=16 and (e[2]&7) not in ch) and not(e[0]==2 and solo!='psg') and not(e[0]==3 and solo!='drums')]
        out=bytearray();w=0;loop=0;mx=0
        s.starts=[t/60 for t in starts]+[total/60]
        def flush():
            nonlocal w
            while w>0:k=min(w,127);out.append(0x80|k);w-=k
        for f in range(-SW,total):
            if f==0:flush();loop=len(out)
            l=ev.get(f)
            if not l:w+=1;continue
            flush();l=order(l);
            # a key-off that is followed by a key-on of the same channel stays; exact duplicates go
            seen=set();l=[e for e in l if not(e in seen or seen.add(e))] if all(e[0]!=2 for e in l) else l
            assert len(l)<127,(name,f,len(l));mx=max(mx,len(l));out.append(len(l))
            for e in l:out+=bytes((e[0],e[1],e[2]&255))
        flush();out+=bytes((255,loop>>8,loop&255));assert loop<65536
        s.info='%5.1f s  %6d bytes  busiest frame %d writes'%(total/60,len(out),mx)
        return bytes(out)
