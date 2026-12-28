"""Original PSG tunes + effects, written straight to PSGlib's .psg stream format."""
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def freq(n):
    k=N[n[0]]; i=1
    if n[1]=='#': k+=1;i=2
    if n[1]=='b': k-=1;i=2
    return 440*2**((k-9+12*(int(n[i])-4))/12)
def per(f): return max(1,min(1023,round(3579545/(32*f))))
class PSG:
    def __init__(s): s.o=bytearray(); s.w=0; s.st={}
    def flush(s):
        while s.w: k=min(8,s.w); s.o.append(0x37+k); s.w-=k      # 0x38+n = end of frame, n extra
    def b(s,v): s.flush(); s.o.append(v)
    def tone(s,c,p):
        if s.st.get(('t',c))==p: return
        s.st['t',c]=p; s.b(0x80|c<<5|p&15); s.b(0x40|p>>4)
    def vol(s,c,v):
        v=max(0,min(15,int(v)))
        if s.st.get(('v',c))==v: return
        s.st['v',c]=v; s.b(0x90|c<<5|v)
    def noise(s,m,force=False):
        if not force and s.st.get('n')==m: return
        s.st['n']=m; s.b(0xE0|m)
    def frame(s): s.w+=1
    def end(s): s.flush(); s.o.append(0); return bytes(s.o)
def seq(txt):
    """'A4:2 .:2' -> per-16th list of (note, age16)"""
    out=[]
    for t in txt.split():
        n,l=t.split(':')
        for i in range(int(l)): out.append((None if n=='.' else n,i))
    return out
def song(mel,bass,arp,drums,speed,loop=True,mv=2):
    p=PSG(); 
    if loop: p.o.append(1)
    L=len(mel)
    for i in range(L):
        for f in range(speed):
            n,a=mel[i]; t=a*speed+f
            if n:
                vib=1+.006*((0,1,2,1,0,-1,-2,-1)[(t>>1)&7]) if t>14 else 1
                p.tone(0,per(freq(n)*vib)); p.vol(0,mv+min(7,t//7))
            else: p.vol(0,15)
            n,a=bass[i%len(bass)]; t=a*speed+f
            if n: p.tone(1,per(freq(n)*(2 if t<1 else 1))); p.vol(1,3+min(12,t//3))
            else: p.vol(1,15)
            ch=arp[(i//16)%len(arp)]; k=(i*speed+f)//2
            p.tone(2,per(freq(ch[k%len(ch)]))); p.vol(2,8+min(5,((i%4)*speed+f)//4))
            d=drums[i%len(drums)]; 
            if d=='k':
                if f==0:p.noise(6)
                p.vol(3,3+f*3)
            elif d=='s':
                if f==0:p.noise(5)
                p.vol(3,3+f*2)
            elif d=='h':
                if f==0:p.noise(4)
                p.vol(3,8+f*3)
            else: p.vol(3,15)
            p.frame()
    if not loop:
        for c in range(4): p.vol(c,15)
        p.frame()
    return p.end()
def bassline(roots,pat):
    o=[]
    for r in roots:
        hi=r[:-1]+str(int(r[-1])+1)
        for ch in pat: o.append((None,0) if ch=='.' else (r,0) if ch=='r' else (hi,0) if ch=='o' else (o[-1][0],o[-1][1]+1))
    return o
CH={'Dm':['D4','F4','A4','D5'],'Bb':['D4','F4','Bb4','D5'],'C':['C4','E4','G4','C5'],'Gm':['D4','G4','Bb4','D5'],
    'A':['C#4','E4','A4','C#5'],'F':['C4','F4','A4','C5'],'Em':['E4','G4','B4','E5'],'D':['D4','F#4','A4','D5'],'Am':['C4','E4','A4','C5']}
def tunes():
    game=song(seq("""
 D5:3 .:1 A4:2 D5:2 F5:3 E5:1 D5:4   C5:3 .:1 G4:2 C5:2 E5:6 .:2
 Bb4:3 .:1 F4:2 Bb4:2 D5:3 F5:1 G5:4   A5:4 G5:2 E5:2 C#5:4 E5:4
 F5:3 .:1 D5:2 F5:2 A5:3 G5:1 F5:4   E5:3 .:1 C5:2 E5:2 G5:6 .:2
 D5:2 G5:2 Bb5:4 A5:2 G5:2 F5:4   E5:4 C#5:4 A4:6 .:2
 A5:6 F5:2 D5:4 F5:4   G5:6 E5:2 C5:4 E5:4
 F5:2 E5:2 F5:2 G5:2 A5:4 Bb5:4   A5:8 E5:4 C#5:4
 D5:2 .:2 D5:2 F5:2 .:2 F5:2 A5:4   G5:2 .:2 G5:2 E5:2 .:2 E5:2 C5:4
 Bb4:2 C5:2 D5:2 F5:2 E5:2 D5:2 C#5:2 E5:2   D5:12 .:4"""),
     bassline("D3 C3 Bb2 A2 D3 C3 G3 A2 D3 C3 Bb2 A2 D3 C3 Bb2 D3".split(),"r.rro.r.r.rro.ro"),
     [CH[c] for c in "Dm C Bb A Dm C Gm A Dm C Bb A Dm C Bb Dm".split()],"k.h.s.hkk.h.s.hh",6)
    title=song(seq("""
 A4:6 D5:2 F5:8   E5:6 C5:2 G4:8   Bb4:6 D5:2 G5:6 F5:2   E5:8 C#5:8
 F5:6 E5:2 D5:4 A4:4   C5:6 D5:2 E5:4 G5:4   F5:4 D5:4 Bb4:4 D5:4   A4:14 .:2"""),
     bassline("D3 C3 Bb2 A2 F3 C3 Bb2 A2".split(),"r--r--r-o--r--o-"),
     [CH[c] for c in "Dm C Gm A F C Bb A".split()],"k...h...s...h.h.",8,mv=3)
    clear=song(seq("D5:2 F5:2 A5:2 D6:4 C6:2 A5:2 G5:2 A5:2 C6:2 D6:10"),seq("D3:4 F3:4 C3:4 G3:4 D3:16"),[CH['Dm'],CH['F']],"k.h.k.h.k.k.k...",6,False)
    over=song(seq("D5:4 C5:4 Bb4:4 A4:4 F4:4 E4:4 D4:12 .:2"),seq("Bb2:8 A2:8 G3:4 A2:4 D3:14"),[CH['Bb'],CH['A'],CH['Dm']],"k...h...",7,False)
    return dict(MUS_GAME=game,MUS_TITLE=title,MUS_CLEAR=clear,MUS_OVER=over)
def story_tunes():
    CH.update({'Eb':['Eb4','G4','Bb4','Eb5'],'Fm':['C4','F4','Ab4','C5']})
    a=song(seq("""
 G4:8 Bb4:4 D5:4   C5:12 Bb4:4   A4:8 F4:4 C5:4   Bb4:4 A4:4 G4:8
 G4:8 Bb4:4 D5:4   F5:8 Eb5:4 D5:4   C5:8 A4:4 F#4:4   G4:14 .:2"""),
     bassline("G3 Eb3 F3 G3 G3 Bb2 D3 G3".split(),"r-----o-----r---"),
     [CH[c] for c in "Gm Eb F Gm Gm Bb D Gm".split()] if 'D' in CH else [CH[c] for c in "Gm Eb F Gm Gm Bb Bb Gm".split()],"................k.......h.......",9,mv=3)
    b=song(seq("""
 F4:4 A4:4 C5:8   D5:4 C5:4 A4:8   Bb4:4 D5:4 F5:6 E5:2   E5:4 D5:4 C5:8
 F5:6 G5:2 A5:8   G5:4 F5:4 D5:8   Bb4:4 D5:4 G5:4 E5:4   F5:14 .:2"""),
     bassline("F3 D3 Bb2 C3 F3 D3 C3 F3".split(),"r--r--o-r--r--o-"),
     [CH[c] for c in "F Dm Bb C F Dm C F".split()],"k...h...s...h...",8,mv=2)
    return dict(MUS_STORY=a,MUS_ENDING=b)
def beast_tunes():
    """One theme per beast (the first keeps MUS_GAME) and one for the guardians."""
    CH.update({'G':['D4','G4','B4','D5'],'Cm':['C4','Eb4','G4','C5'],'Ab':['C4','Eb4','Ab4','C5'],'B':['D#4','F#4','B4','D#5'],'E':['E4','G#4','B4','E5'],'Bbm':['C#4','F4','Bb4','C#5'],'Fm':['C4','F4','Ab4','C5'],'Eb':['Eb4','G4','Bb4','Eb5'],'F#':['C#4','F#4','Bb4','C#5']})
    c=lambda t:[CH[x] for x in t.split()]
    def mk(mel,roots,pat,ch,dr,sp,mv=2):
        m=seq(mel); assert len(m)==16*len(roots.split())==16*len(ch.split()),(len(m),roots); return song(m,bassline(roots.split(),pat),c(ch),dr,sp,mv=mv)
    hesper=mk("""
 Bb4:4 D5:2 G5:6 F5:2 D5:2   Eb5:6 D5:2 C5:4 Bb4:4   A4:4 C5:2 F5:6 Eb5:2 C5:2   D5:10 .:2 D5:2 Eb5:2
 F5:4 D5:2 Bb4:6 D5:2 F5:2   G5:6 F5:2 Eb5:4 G5:4   F#5:4 A5:4 G5:2 F#5:2 D5:4   G5:12 .:4
 G5:2 .:1 G5:1 Bb5:4 A5:4 G5:4   F5:2 .:1 F5:1 A5:4 G5:4 F5:4   Eb5:4 G5:4 D5:4 F5:4   C5:4 Eb5:4 D5:8""",
     "G3 Eb3 F3 D3 Bb2 C3 D3 G3 G3 F3 Eb3 D3","r--o..r-r--o..o-","Gm Eb F Dm Bb Cm D Gm Gm F Eb D","k..hs..hk.k.s.h.",7)
    barn=mk("""
 A4:1 .:1 A4:1 .:1 C5:2 E5:2 D5:2 C5:2 A4:4   G4:1 .:1 G4:1 .:1 B4:2 D5:2 C5:2 B4:2 G4:4
 F4:2 A4:2 C5:2 F5:2 E5:4 C5:4   E5:2 D5:2 C5:2 B4:2 G#4:4 B4:4
 A4:1 .:1 A4:1 .:1 C5:2 E5:2 A5:4 G5:4   F5:1 .:1 F5:1 .:1 E5:2 D5:2 C5:4 D5:4
 E5:2 C5:2 A4:2 C5:2 B4:2 G#4:2 E4:4   A4:6 .:2 E5:2 .:2 A5:2 .:2""",
     "A2 G3 F3 E3 A2 D3 E3 A2","r.r-o.r.r.r-o.o.","Am G F E Am Dm E Am","k..kh.s.k..kh.sh",6)
    thorn=mk("""
 D5:2 Eb5:2 D5:2 C5:2 D5:2 A4:2 D5:4   Eb5:2 F5:2 Eb5:2 D5:2 C5:2 Bb4:2 C5:4
 D5:2 Eb5:2 F5:2 G5:2 A5:2 G5:2 F5:4   Eb5:2 D5:2 C5:2 Bb4:2 C#5:4 E5:4
 A5:3 G5:1 F5:2 D5:2 A5:3 G5:1 F5:4   Bb5:3 A5:1 G5:2 Eb5:2 Bb5:3 A5:1 G5:4
 A5:2 F5:2 D5:2 F5:2 E5:2 C#5:2 A4:2 C#5:2   D5:4 D5:2 D5:2 D5:8
 F5:2 D5:2 A4:2 D5:2 F5:2 A5:2 F5:2 D5:2   Eb5:2 C5:2 G4:2 C5:2 Eb5:2 G5:2 Eb5:2 C5:2""",
     "D3 C3 Bb2 A2 D3 Eb3 A2 D3 Bb2 C3","rrorrrorrrorroro","Dm Cm Bb A Dm Eb A Dm Bb Cm","k.hhs.hhk.hhs.sh",5)
    twins=mk("""
 E5:2 G5:2 .:4 B4:2 D5:2 .:4   E5:2 G5:2 A5:2 G5:2 F#5:4 D5:4   C5:2 E5:2 .:4 G4:2 B4:2 .:4   B4:2 D#5:2 F#5:2 A5:2 G5:4 F#5:4
 E5:4 B4:2 E5:2 G5:4 E5:4   D5:4 A4:2 D5:2 F#5:4 D5:4   C5:2 D5:2 E5:2 G5:2 F#5:2 E5:2 D#5:4   E5:12 .:4""",
     "E3 D3 C3 B2 E3 D3 B2 E3","r..r..o.r..r..o.","Em D C B Em D B Em","k..h..k.s..h..h.",6)
    ossu=mk("""
 C5:3 .:1 C5:2 Eb5:2 G5:6 F5:2   Eb5:3 .:1 D5:2 C5:2 Ab4:6 Bb4:2   F5:3 .:1 F5:2 G5:2 Ab5:6 G5:2   F5:2 Eb5:2 D5:2 B4:2 D5:4 G5:4
 C5:2 G4:2 C5:2 Eb5:2 G5:4 C6:4   Bb5:3 .:1 Ab5:2 G5:2 F5:4 Eb5:4   Ab5:4 G5:2 F5:2 Eb5:4 D5:4   C5:6 .:2 C5:2 .:2 C5:2 .:2""",
     "C3 Ab2 F3 G3 C3 Bb2 F3 C3".replace("Ab2","Ab3"),"r-r.o.r-r-r.o.oo","Cm Ab Fm G Cm Eb Fm Cm","k.k.s.h.kkk.s.hs",7)
    guard=mk("""
 A4:2 A4:1 .:1 Bb4:2 A4:2 Eb5:4 D5:4   A4:2 A4:1 .:1 Bb4:2 A4:2 F5:4 E5:4   Bb4:2 Bb4:1 .:1 C5:2 Bb4:2 G5:4 F5:4   A5:2 G5:2 F5:2 E5:2 D5:2 C#5:2 Bb4:2 A4:2
 D5:2 F5:2 D5:2 Ab5:4 G5:2 F5:4   Eb5:2 G5:2 Eb5:2 Bb5:4 A5:2 G5:4   F5:2 E5:2 F5:2 A5:2 G5:2 F5:2 E5:2 D5:2   C#5:4 E5:4 A5:4 C#5:4""",
     "A2 A2 Bb2 A2 D3 Eb3 Bb2 A2","rrorrrorrorrrror","A A Bb A Dm Eb Bb A","kshskshhkshskshs",5)
    return dict(MUS_B1=hesper,MUS_B2=barn,MUS_B3=thorn,MUS_B4=twins,MUS_B5=ossu,MUS_GUARD=guard)
def fx(tone=None,noise=None,n=10,v0=2,dv=1.0):
    p=PSG()
    for f in range(n):
        if tone: p.tone(2,max(1,min(1023,int(tone(f))))); p.vol(2,v0+f*dv)
        if noise:
            if f==0 or noise(f)!=noise(f-1): p.noise(noise(f),True)
            p.vol(3,v0+f*dv)
        p.frame()
    if tone:p.vol(2,15)
    if noise:p.vol(3,15)
    p.frame(); return p.end()
def sfx():
    return dict(SFX_SHOT=fx(lambda f:60+f*38,None,7,4,1.4),SFX_HIT=fx(None,lambda f:4+min(2,f//4),14,1,1),
     SFX_SEAL=fx(lambda f:[400,300,200,150][f%4]-f*2,lambda f:4+f%3,34,0,.42),
     SFX_DIE=fx(lambda f:200+f*18+(f%3)*60,lambda f:5+(f//20),45,0,.33),
     SFX_GATE=fx(lambda f:420-(f%12)*30-f*2,None,48,2,.25),SFX_PULSE=fx(lambda f:90+abs((f%16)-8)*28,lambda f:4,40,0,.36),
     SFX_WAVE=fx(lambda f:[214,170,143,107][min(3,f//5)],None,24,2,.4),SFX_VENT=fx(lambda f:900-f*30,None,18,4,.5),
     SFX_POWER=fx(lambda f:[285,226,190,142,113,95][min(5,f//3)],None,22,1,.5),SFX_SHIELD=fx(lambda f:120+(f%4)*60+f*8,lambda f:4,24,1,.5),
     SFX_BEACON=fx(lambda f:[226,170][min(1,f//6)],None,18,3,.5),SFX_CRACK=fx(lambda f:500-f*20,lambda f:5,10,2,1.1),SFX_ROAR=fx(lambda f:900-(f%9)*50+f*2,lambda f:6,50,0,.28),
     SFX_CLINK=fx(lambda f:45 if f<2 else 60,None,5,5,2))
