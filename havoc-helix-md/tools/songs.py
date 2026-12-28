"""Original soundtrack for HAVOC HELIX: a small offline tracker/synth that writes one compact PSG register stream per song.
voices: 0 bass + pitch-drop kick, 1 lead (vibrato, slides, echo), 2 chords/arpeggios/harmony, 3 noise drums"""
import re
PC=dict(zip('C C# D D# E F F# G G# A A# B'.split(),range(12)));PC.update(Bb=10,Eb=3,Ab=8)
def midi(s):m=re.match(r'([A-G][#b]?)(\d)$',s);return PC[m[1]]+12*(int(m[2])+1)
def per(m):return max(1,min(1023,round(3579545/32/(440*2**((m-69)/12)))))
CH={'':(0,4,7),'m':(0,3,7),'7':(0,4,7,10),'m7':(0,3,7,10),'M7':(0,4,7,11),'s4':(0,5,7),'9':(0,4,7,14)}
def chord(s):m=re.match(r'([A-G][#b]?)(.*)$',s);return PC[m[1]],CH[m[2]]
def lead(t):
    ev=[];p=0
    for bar in t.strip().split('\n'):
        b=p
        for w in bar.split():
            n,l=w.split(':');sl=n[0]=='~';n=n.lstrip('~');l=int(l)
            if n!='-':ev.append((p,l,midi(n),sl))
            p+=l
        assert p-b==16,bar
    return ev
KICK='x...x...x...x...'
SONGS={}
# ---- title: broad heroic theme, D minor ----
SONGS['title']=dict(tick=7,loop=2,sec=[
 dict(ch='Dm Dm',bass='0...0...0...0.7.',harm='swell',dr=('','','x...x...x...x...')),
 dict(ch='Dm Bb F C Gm Dm A7 A',bass='0.0.c.0.0.0.c.7.',harm='arp',dr=('x.....x.x.......','....x.......x...','..x...x...x...x.'),lead='''D5:3 F5:3 A5:6 G5:2 F5:2
F5:3 D5:3 Bb4:6 D5:4
C5:3 F5:3 A5:6 Bb5:2 A5:2
G5:4 E5:4 C5:8
Bb5:3 A5:3 G5:6 D5:4
A5:3 G5:3 F5:6 D5:4
E5:4 C#5:4 E5:4 A5:4
~C#6:6 B5:2 A5:6 -:2'''),
 dict(ch='Bb C Dm F Gm C A7 Dm',bass='0.0.c.0.0.c.0.c.',harm='third',dr=('x.....x.x..x....','....x.......x..x','x.x.x.x.x.x.x.x.'),lead='''D6:6 C6:2 Bb5:4 F5:4
E6:6 D6:2 C6:4 G5:4
F6:6 E6:2 D6:4 A5:4
C6:4 A5:4 F5:8
D6:3 Bb5:3 G5:2 Bb5:3 D6:3 ~G6:2
E6:4 C6:4 G5:4 C6:4
C#6:4 E6:4 A5:4 C#6:4
~D6:12 -:4''')])
# ---- Rust Canyon: galloping A minor road rock ----
RA='''E5:3 D5:3 E5:4 A4:2 C5:2 D5:2
E5:3 G5:3 E5:6 -:4
F5:3 E5:3 C5:4 A4:2 C5:2 F5:2
D5:3 E5:1 D5:4 B4:4 G4:4
E5:3 D5:3 E5:4 A5:2 G5:2 E5:2
G5:3 E5:3 C5:6 D5:2 E5:2
'''
SONGS['rust']=dict(tick=6,loop=2,sec=[
 dict(ch='Am Am',bass='0.000.000.000.7c',harm='',dr=('x...x...x...x...','............x.xx','x.x.x.x.x.x.x.x.')),
 dict(ch='Am Am F G Am C Dm E',bass='0.000.000.000.7c',harm='stab',dr=('x.....x.x.....x.','....x.......x...','x.x.x.x.x.x.x.x.'),lead=RA+'''F5:3 E5:1 D5:4 F5:3 A5:3 F5:2
E5:6 ~G#5:2 B5:4 E5:4'''),
 dict(ch='Am Am F G Am C F E',bass='0.000.000.0c0.7c',harm='arp',dr=('x.....x.x.....x.','....x..x....x..x','x.x.x.x.x.x.x.x.'),lead=RA+'''F5:3 A5:3 G5:2 F5:2 E5:2 C5:2 D5:2
E5:3 D5:3 B4:2 ~E5:6 -:2'''),
 dict(ch='F G Am C F G E E7',bass='0.0c0.0c0.0c0.7c',harm='third',dr=('x..x..x.x..x..x.','....x.......x...','xxx.xxx.xxx.xxx.'),lead='''A5:6 G5:2 F5:4 C5:4
B5:6 A5:2 G5:4 D5:4
~C6:6 B5:2 A5:4 E5:4
G5:4 E5:2 G5:2 C6:8
A5:3 C6:3 A5:2 F5:4 A5:4
B5:3 D6:3 B5:2 G5:4 B5:4
G#5:4 B5:4 ~E6:8
D6:2 C6:2 B5:2 G#5:2 E5:4 -:4'''),
 dict(ch='Am C Dm E',bass='0.0c..0.0...0.7.',harm='octave',dr=('x.......x.......','....x.......x...','..x...x...x...x.'),lead='''A4:2 A4:1 C5:1 D5:2 E5:2 A4:2 G4:2 A4:4
C5:2 C5:1 D5:1 E5:2 G5:2 E5:2 D5:2 C5:4
D5:2 D5:1 E5:1 F5:2 A5:2 F5:2 E5:2 D5:4
E5:2 E5:1 F5:1 E5:2 D5:2 B4:2 G#4:2 E5:4''')])
# ---- Neon Docks: E minor night drive, four on the floor ----
NA='''B4:6 E5:6 F#5:4
G5:6 E5:6 C5:4
D5:6 B4:6 D5:4
F#5:4 E5:4 D5:8
B4:6 E5:6 G5:4
A5:6 G5:6 E5:4
C5:4 E5:4 A5:4 G5:4
F#5:6 D#5:6 B4:4'''
NB='''G5:3 G5:3 E5:2 G5:3 E5:3 G5:2
A5:3 A5:3 F#5:2 A5:3 F#5:3 A5:2
B5:4 G5:2 E5:2 B5:3 A5:3 G5:2
~D6:6 B5:2 G5:4 D5:4
E6:3 D6:3 C6:2 G5:3 C6:3 E6:2
F#6:3 E6:3 D6:2 A5:3 D6:3 F#6:2
D#6:4 B5:4 F#5:4 A5:4
G5:4 F#5:2 ~E5:8 -:2'''
NAc='Em C G D Em C Am B7';NBc='C D Em G C D B7 Em';OFF='..x...x...x...x.'
SONGS['neon']=dict(tick=7,loop=4,sec=[
 dict(ch='Em C G D',bass='..0c..0c..0c..0c',harm='run',dr=(KICK,'','....x...x...x.x.')),
 dict(ch=NAc,bass='..0c..0c..0c..0c',harm='run',dr=(KICK,'....x.......x...',OFF),lead=NA),
 dict(ch=NBc,bass='0.0c..0c0.0c..0c',harm='gate',dr=(KICK,'....x.......x..x','xxx.xxx.xxx.xxx.'),lead=NB),
 dict(ch='Am Em C B7',bass='0.......0.......',harm='run',dr=('x...............','............x.xx',''),lead='''E5:8 C5:8
B4:8 G5:8
G5:8 E5:8
F#5:4 A5:4 ~B5:8'''),
 dict(ch=NBc,bass='0.0c..0c0.0c..0c',harm='third',dr=(KICK,'....x.......x..x','xxx.xxx.xxx.xxx.'),lead=NB)])
# ---- Glacier Works: racing D major, breakbeat and sparkling runs ----
GA='''A5:4 F#5:2 D5:2 E5:2 F#5:6
E5:4 C#5:2 A4:2 C#5:2 E5:6
F#5:4 D5:2 B4:2 D5:2 F#5:4 A5:2
B5:6 A5:2 G5:4 D5:4
A5:4 F#5:2 D5:2 F#5:2 A5:6
C#6:4 B5:2 A5:2 E5:2 A5:6
B5:3 A5:3 G5:2 D5:3 G5:3 B5:2
A5:6 G5:2 E5:4 C#5:4'''
GB='''D6:8 C#6:4 B5:4
A5:8 C#6:4 A5:4
B5:6 G5:2 D5:4 G5:4
F#5:8 ~A5:8
G5:4 B5:4 E6:6 D6:2
D6:4 B5:4 G5:4 B5:4
C#6:4 E6:4 A5:4 C#6:4
~E6:6 D6:2 C#6:2 B5:2 A5:4'''
GAc='D A Bm G D A G A7';GBc='Bm F#m G D Em G A A7';BRK=('x.....x...x.....','....x..x....x..x','x.x.x.x.x.x.x.x.')
SONGS['ice']=dict(tick=5,loop=2,sec=[
 dict(ch='D A',bass='0.......0...7...',harm='run',dr=('x.......x.......','..............xx','..x...x...x...x.')),
 dict(ch=GAc,bass='0.7.c.7.0.7.c.7.',harm='gate',dr=BRK,lead=GA),
 dict(ch=GAc,bass='0.7.c.7.0.7.c.7.',harm='third',dr=BRK,lead=GA),
 dict(ch=GBc,bass='0.0.c.0.0.0.c.7.',harm='arp',dr=('x..x..x...x..x..','....x.......x..x','xxx.xxx.xxx.xxx.'),lead=GB),
 dict(ch='G A Bm A',bass='0.......0.......',harm='run',dr=('x...............','........x.......',''),lead='''D5:2 G5:2 B5:4 -:8
E5:2 A5:2 C#6:4 -:8
F#5:2 B5:2 D6:4 -:4 C#6:4
E6:4 C#6:4 A5:4 E5:4'''),
 dict(ch=GBc,bass='0.0.c.0.0.0.c.7.',harm='third',dr=('x..x..x...x..x..','....x.......x..x','xxx.xxx.xxx.xxx.'),lead=GB)])

# ---- jingles: play once, then rest on silence ----
SONGS['win']=dict(tick=5,loop=-1,sec=[dict(ch='D G A D',bass='0.0.0.c.0.0.c.7.',harm='third',dr=('x...x...x...x...','..............xx','x.x.x.x.x.x.x.x.'),lead='''D5:2 F#5:2 A5:2 D6:6 A5:4
B5:3 B5:3 D6:2 G6:6 F#6:2
E6:3 C#6:3 E6:2 A6:4 G6:2 E6:2
~F#6:14 -:2''')])
SONGS['done']=dict(tick=6,loop=-1,sec=[dict(ch='G Em A D',bass='0...0...c...7...',harm='third',dr=('x.......x.......','....x.......x...','..x...x...x...x.'),lead='''D5:4 G5:4 B5:6 A5:2
G5:4 E5:4 B4:8
C#5:4 E5:4 A5:6 G5:2
F#5:12 -:4''')])
import math
def voice_low(pc,lo):
    m=lo
    while m%12!=pc:m+=1
    return m
def render(name):
    """-> frames [(tone0,vol0,tone1,vol1,tone2,vol2,noise_ctrl or None,noise_vol)], loop frame"""
    S=SONGS[name];tk=S['tick'];bars=sum(len(s['ch'].split()) for s in S['sec']);n=bars*16*tk
    T=[[1]*n for _ in range(3)];V=[[15.]*n for _ in range(4)];NC=[None]*n;b0=0
    for s in S['sec']:
        cs=[chord(c) for c in s['ch'].split()];o=b0*16*tk
        # lead: quick attack, slow fade, delayed vibrato, slides, and a quiet echo of the last note in the tail
        L=lead(s['lead']) if s.get('lead') else [];prev=None
        for (st,ln,m,sl) in L:
            f0=o+st*tk;d=ln*tk;gate=max(5,int(d*(.72 if ln>2 else .8)));gate=min(gate,d-2) if ln>1 else d-1
            for f in range(d):
                if f<gate:
                    x=m
                    if sl and f<6:x=m-2*(1-f/6)
                    elif f>13:x=m+.22*math.sin((f-13)*2*math.pi/10)*min(1,(f-13)/12)
                    a=[3.,1.][min(f,1)]+min(f,46)*.07
                else:
                    x=m if prev is None else prev;a=7.5+(f-gate)*.22   # echo
                T[1][f0+f]=per(x);V[1][f0+f]=min(a,15)
            prev=m
        for bi,(root,iv) in enumerate(cs):
            bo=o+bi*16*tk;r=voice_low(root,45)          # A2 is the chip's floor
            pat=s['bass']
            for i,ch in enumerate(pat):
                if ch=='.':continue
                m=r+{'0':0,'7':7,'c':12}[ch];ln=1
                while i+ln<16 and pat[i+ln]=='.' and ln<4:ln+=1
                for f in range(ln*tk-1):T[0][bo+i*tk+f]=per(m+(12 if f==0 else 0));V[0][bo+i*tk+f]=min(15,2+f*(.22 if ln>1 else .5))
            # third voice
            tones=[voice_low((root+q)%12,57) for q in iv];tones.sort();h=s['harm']
            for i in range(16):
                fo=bo+i*tk
                if h in('arp','gate','stab','swell'):
                    hit={'arp':'x..x..x.x..x..x.','gate':'x.xxx.xxx.xxx.xx','stab':'..x...x...x...x.','swell':'x...............'}[h]
                    k=i
                    while k>=0 and hit[k]!='x':k-=1
                    if k<0:continue
                    for f in range(tk):
                        e=(i-k)*tk+f;q=bo+i*tk+f-bo;t=tones[(q//2)%len(tones)]+(12 if h!='stab' else 0)
                        a=(6+e*.42) if h!='swell' else 12-min(6,(bi*16*tk+q)/28)
                        T[2][fo+f]=per(t);V[2][fo+f]=min(15,a)
                elif h=='run':
                    up=tones+[t+12 for t in tones];sq=[0,2,1,3,2,4,3,5,4,3,5,2,4,1,3,2];t=up[sq[i]%len(up)]+12
                    for f in range(tk):T[2][fo+f]=per(t);V[2][fo+f]=min(15,(5.5 if i%4==0 else 7)+f*.55)
        if s['harm'] in('third','octave'):
            for (st,ln,m,sl) in L:
                root,iv=cs[st//16];d=ln*tk
                if s['harm']=='octave':h=m-12
                else:
                    c=[m-k for k in range(3,10) if (m-k-root)%12 in [q%12 for q in iv]];h=c[0] if c else m-12
                for f in range(d-1):T[2][o+st*tk+f]=per(h);V[2][o+st*tk+f]=min(15,5+f*.13)
        kd,sn,hh=[x.ljust(16,'.') for x in s['dr']]
        for bi in range(len(cs)):
            last=bi==len(cs)-1
            for i in range(16):
                fo=o+(bi*16+i)*tk
                sn_=sn[i]=='x' or(last and i>=12 and s['dr'][1]!='')      # snare roll closes every section
                if kd[i]=='x':
                    for f,(m,a) in enumerate(((69,0),(60,0),(52,1),(45,2))):T[0][fo+f]=per(m);V[0][fo+f]=a
                if sn_:env=(0xE5,[2,3,5,6.5,8,10,12][:tk]);
                elif kd[i]=='x':env=(0xE6,[5,9,13])
                elif hh[i]=='x':env=(0xE4,[7,10,13] if i%4!=2 else [6,8,10,12])
                else:continue
                NC[fo]=env[0]
                for f in range(tk):V[3][fo+f]=env[1][f] if f<len(env[1]) else 15
        b0+=len(cs)
    q=lambda v:max(0,min(15,int(round(v))))
    if S['loop']<0:
        for c in range(4):V[c]+=[15.]*4
        for c in range(3):T[c]+=[1]*4
        NC+=[None]*4;n+=4;S=dict(S,loop=(n-2)/(16*tk))
    return [(T[0][f],q(V[0][f]),T[1][f],q(V[1][f]),T[2][f],q(V[2][f]),NC[f],q(V[3][f])) for f in range(n)],round(S['loop']*16*tk)
def encode(fr,loop):
    """one record per frame: change mask then register bytes; returns records"""
    rec=[];st=[None]*8
    for i,x in enumerate(fr):
        if i==loop:st=[None]*8
        m=0;b=[]
        for c in range(3):
            t,v=x[c*2],x[c*2+1]
            if v<15 and st[c*2]!=t:m|=1<<c*2;b+=[0x80|c<<5|t&15,t>>4];st[c*2]=t
            if st[c*2+1]!=v:m|=2<<c*2;b+=[0x90|c<<5|v];st[c*2+1]=v
        if x[6] is not None:m|=0xC0;b+=[0xF0|x[7],x[6]];st[7]=x[7]
        elif st[7]!=x[7]:m|=0x40;b+=[0xF0|x[7]];st[7]=x[7]
        rec.append(bytes([m]+b))
    return rec
def pack(put,new,room,where):
    """store all songs; 0x80 = continue in next bank, 0x81 = jump to loop point. returns table rows"""
    rows=[]
    for name in('title','rust','neon','ice','win','done'):
        fr,loop=render(name);rec=encode(fr,loop);new()
        start=where();lp=None
        for i,r in enumerate(rec):
            if room()<len(r)+2:put(b'\x80');new()
            if i==loop:lp=where()
            put(r)
        put(b'\x81');rows.append((*start,*lp));print('music',name,'%.1fs'%(len(fr)/60),'loop %.1fs'%((len(fr)-loop)/60),sum(map(len,rec)),'bytes, worst frame',max(map(len,rec)))
    return rows
if __name__=='__main__':
    # musical sanity: strong-beat melody notes against the chord, and voice ranges
    for name,S in SONGS.items():
        ok=tot=0
        for s in S['sec']:
            if not s.get('lead'):continue
            L=lead(s['lead']);cs=[chord(c) for c in s['ch'].split()];assert L[-1][0]<len(cs)*16 and sum(1 for _ in s['lead'].strip().split('\n'))==len(cs),name
            for st,ln,m,_ in L:
                if ln>=4 or st%8==0:
                    r,iv=cs[st//16];tot+=1;g=(m-r)%12 in[q%12 for q in iv];ok+=g
                    if not g:print('  ',name,'bar',st//16+1,'step',st%16,'non-chord note',m-60)
        print(name,'long/strong notes on chord tones %d/%d'%(ok,tot))
