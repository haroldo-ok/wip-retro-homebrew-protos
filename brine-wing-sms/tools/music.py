"""Original Brinewing score + sfx -> PSGlib byte streams."""
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def midi(s):
    n=N[s[0]]; i=1
    while s[i] in '#b': n+=1 if s[i]=='#' else -1; i+=1
    return n+12*(int(s[i:])+1)
def div(m):
    d=round(3579545/32/(440*2**((m-69)/12)))
    while d>1023: d//=2
    return d
class W:
    def __init__(s): s.o=bytearray(); s.p=0; s.t=[None]*3; s.v=[None]*4; s.n=None
    def flush(s):
        while s.p>0: k=min(8,s.p); s.o.append(0x38+k-1); s.p-=k
    def tone(s,c,d):
        if s.t[c]==d: return
        s.flush(); o=s.t[c]; s.o.append(0x80|c<<5|d&15)
        if o is None or o>>4!=d>>4: s.o.append(0x40|d>>4)
        s.t[c]=d
    def vol(s,c,v):
        v=max(0,min(15,int(v)))
        if s.v[c]!=v: s.flush(); s.o.append(0x90|c<<5|v); s.v[c]=v
    def noise(s,n): s.flush(); s.o.append(0xE0|n); s.n=n
    def frame(s): s.p+=1
import re
Q={'':(0,4,7),'m':(0,3,7),'7':(0,4,10),'m7':(0,3,10),'maj7':(0,4,11),'6':(0,4,9)}
def chord(c):
    m=re.match(r'([A-G][#b]?)(.*)',c); r=midi(m[1]+'4')
    return r%12,[r%12+x for x in Q[m[2]]]
def bassnote(pc):                    # the PSG bottoms out at A2, so roots live in A2..G#3
    return 45+(pc-45)%12
# bass patterns: r root, o octave, f fifth, a approach note into the next bar, . hold/decay, - cut
BP=dict(drive='r.rro.r.r.rof.oa', gallop='r.rrr.rrr.rro.fa', pulse='r...r...r...f.a.', half='r.......f.....a.',
        tick='r-o-r-o-r-f-r-oa', walk='r...f...o...f.a.', slow='r.......f.......', stomp='r..r..o.r..rr.oa')
DR=dict(rock='k.h.s.hkk.h.s.h.', rock2='k.hhs.hkh.k.s.ho', fill='k.h.s.hkk.ssstss', half='k...h...s...h.h.', heavy='k.hkh.k.s.h.k.hh',
        hfill='k.hkh.k.s.s.tsts', tick='k.hhs.hhkhh.s.hh', tfill='k.hhs.hhkhs.stst', soft='h...h...h...h.h.', none='................',
        swing='k..hs..hk..ks..h', blast='k.k.s.k.k.k.s.kk', bfill='k.k.s.k.s.s.tsts', march='k...s...k.k.s.ss')
LEAD=dict(norm=[3,1,0,0,1,1,2,2,2,3], pluck=[1,0,1,2,3,4,5,6,7,8], soft=[6,4,3,2,2,2,3,3,3,3,3,4])
def compose(step,parts,swing=0,loop=True):
    """parts: dicts with ch (chords, 1/bar), bass, dr (drum names, cycled), v2 (second voice), lead (1 string/bar), env"""
    w=W();
    if loop: w.o.append(1)
    S=[]                              # one record per 16th
    for p in parts:
        ch=p['ch'].split(); assert len(ch)==len(p['lead']),(len(ch),len(p['lead']))
        for bi,c in enumerate(ch):
            row=[]
            for t in p['lead'][bi].split():
                n,l=t.split(':'); sl=n[0]=='~'; n=n.lstrip('~'); l=int(l)
                row+=[(None if n=='-' else midi(n),k,l,sl) for k in range(l)]
            assert len(row)==16,(p['lead'][bi],len(row))
            for s in range(16):
                S.append(dict(c=chord(c),b=BP[p['bass']][s],d=DR[p['dr'][bi%len(p['dr'])]][s],v2=p['v2'],l=row[s],env=LEAD[p.get('env','norm')],s=s))
    n=len(S)
    for k,x in enumerate(S): x['next']=S[(k//16*16+16)%n]['c'][0]
    hold=lambda i:S[i%n]['l']
    age=99; bp=45; bv=3; kick=99; dage=99; dk='.'; prev=None; v2age=0; v2n=None
    for i,x in enumerate(S):
        root,tones=x['c']; st=step+((swing if i%2==0 else -swing)); b=x['b']; s=x['s']
        if b in 'rofa':
            r=bassnote(root); age=0
            bp={'r':r,'o':r+12,'f':r+7,'a':bassnote(x['next'])+(1 if bassnote(x['next'])+1-r<7 else -1)}[b]
            if bp<45: bp+=12
        elif b=='-': age=99
        if x['d']!='.': dk=x['d']; dage=0
        if dk=='k' and dage==0: kick=0
        ln,lk,ll,sl=x['l']
        if lk==0 and ln is not None: pfrom=prev if (sl and prev) else None; prev=ln
        for f in range(st):
            # ch0 bass; a kick is a fast pitch drop layered on it, so the beat survives gunfire on the noise channel
            if kick<3: w.tone(0,div(bp+(22,12,5)[kick])); w.vol(0,0)
            elif age<99:
                w.tone(0,div(bp)); w.vol(0,min(15,(2,1,2,2,3,3,4,4,5,5,6,6,7,8,9,10)[min(15,age//2)]))
            else: w.vol(0,15)
            kick=min(99,kick+1); age=min(99,age+1) if age<99 else 99
            # ch1 lead: shaped attack, delayed vibrato, short gap before the next note
            if ln is None: w.vol(1,15)
            else:
                a=lk*step+f; left=(ll-lk)*step-f; d=div(ln)
                if pfrom and a<5: d=int(div(pfrom)+(d-div(pfrom))*(a+1)/6)
                elif a<2 and x['env'] is not LEAD['soft']: d=div(ln-1) if a==0 else d
                if a>16: d+=round((0,.5,1,.5,0,-.5,-1,-.5)[(a//2)%8]*max(1,d/110))
                w.tone(1,d); w.vol(1,x['env'][min(len(x['env'])-1,a//3)]+(3 if left<=1 and ll>1 else 0))
            # ch2 second voice
            m=x['v2']
            if m=='echo':            # the lead again, 3 sixteenths late and quieter; arpeggio where it rests
                en,ek,el,_=hold(i-3) if (i>=3 or loop) else (None,0,0,0)
                if en is not None and en!=ln: w.tone(2,div(en)+1); w.vol(2,7+min(4,(ek*step+f)//8))
                else: m='arp'
            if m=='harm':            # nearest chord tone below the lead
                if ln is None: m='arp'
                else:
                    c=[t+12*o for t in tones for o in range(2,9) if ln-10<=t+12*o<=ln-3]
                    h=max(c); w.tone(2,div(h)); w.vol(2,5+min(3,(lk*step+f)//8))
            if m=='arp':             # rolling 16ths with an octave lift
                seq=(0,1,2,3,2,1,4,2); q=seq[s%8]; t=60+tones[q%3]+(12 if q>=3 else 0)
                w.tone(2,div(t)); w.vol(2,5+f+(0 if s%4==0 else 1))
            if m=='pad':             # chord shimmer
                w.tone(2,div(60+tones[((i*step+f)//3)%3])); w.vol(2,8+(s%8>5))
            if m=='stab':            # off-beat chord hits
                if s%4==2 or s%8==7: v2age=0
                else: v2age=min(99,v2age) 
                w.tone(2,div(60+tones[(v2age//2)%3])); w.vol(2,min(15,4+v2age)); v2age+=1
            # noise drums
            if dage<99 and dk!='.':
                e={'k':((6,2),(6,5),(6,9)),'s':((4,1),(5,2),(5,3),(5,4),(5,6),(5,8),(5,10),(5,12)),'h':((4,8),(4,11)),
                   'o':((4,7),(4,8),(4,9),(4,10),(4,11),(4,12)),'t':((6,1),(6,3),(6,4),(6,6),(6,8),(6,11))}[dk]
                if dage<len(e):
                    if w.n!=e[dage][0]: w.noise(e[dage][0])
                    w.vol(3,e[dage][1])
                else: w.vol(3,15)
                dage+=1
            else: w.vol(3,15)
            w.frame()
    if not loop:
        for c in range(4): w.vol(c,15)
        w.frame()
    w.flush(); w.o.append(0); return bytes(w.o)
def songs():
    P=lambda **k:k
    A=["A4:3 C5:3 E5:4 D5:2 C5:2 D5:2","C5:6 A4:2 F5:4 E5:4","E5:3 D5:3 ~G5:6 E5:2 D5:2","D5:8 B4:4 G4:2 B4:2",
       "A4:3 C5:3 E5:4 D5:2 C5:2 E5:2","~A5:6 G5:2 F5:4 C5:4","D5:3 F5:3 A5:4 G5:2 F5:2 E5:2","E5:8 G#5:4 B5:4"]
    ac='Am F C G Am F Dm E'
    s1=compose(6,[P(ch=ac,bass='drive',dr=['rock','rock','rock','rock2'],v2='arp',lead=A),
      P(ch=ac,bass='drive',dr=['rock','rock2','rock','fill'],v2='harm',lead=A),
      P(ch='F G Am Am F G C E',bass='gallop',dr=['rock2','rock2','rock2','fill'],v2='echo',lead=["C6:6 B5:2 A5:4 F5:4","B5:6 A5:2 G5:4 D5:4","C6:3 B5:3 A5:2 E5:8","-:4 E5:2 A5:2 B5:2 C6:2 D6:4","C6:6 A5:2 F5:4 A5:4","D6:6 B5:2 G5:4 B5:4","~E6:8 D6:4 C6:4","B5:6 G#5:2 E5:8"]),
      P(ch='Dm Am Bb F Dm Am E E',bass='half',dr=['half']*7+['fill'],v2='pad',lead=["F5:4 E5:4 D5:8","E5:4 C5:4 A4:8","D5:4 F5:4 ~Bb5:6 A5:2","A5:8 F5:4 C5:4","F5:4 G5:4 A5:6 F5:2","E5:4 A5:4 C6:8","B5:3 C6:3 B5:2 G#5:8","E5:2 F5:2 G#5:2 B5:2 E5:2 G#5:2 B5:2 D6:2"])])
    s2=compose(6,[P(ch='Em F Em Dm Em F G Em',bass='stomp',dr=['heavy']*7+['hfill'],v2='stab',lead=["E5:3 F5:3 E5:2 B4:6 D5:2","C5:4 A4:4 F5:6 E5:2","E5:3 F5:3 G5:2 F5:4 E5:4","D5:6 F5:2 A4:8","B4:3 E5:3 F5:2 ~G5:6 E5:2","~A5:6 G5:2 F5:4 C5:4","B5:4 G5:4 D5:4 F5:4","E5:12 -:4"]),
      P(ch='Am Am Em Em F G Am B7',bass='gallop',dr=['heavy','heavy','heavy','hfill'],v2='harm',lead=["A5:6 B5:2 C6:4 A5:4","E5:4 A5:4 C6:6 B5:2","B5:6 G5:2 E5:8","-:2 E5:2 G5:2 B5:2 ~E6:8","C6:4 A5:4 F5:4 A5:4","D6:4 B5:4 G5:4 B5:4","C6:6 B5:2 A5:4 E5:4","D#5:4 F#5:4 A5:4 B5:4"]),
      P(ch='Em F Em F Em F G B7',bass='stomp',dr=['half','half','half','half','heavy','heavy','heavy','hfill'],v2='arp',env='pluck',lead=["E4:2 -:2 E4:2 F4:2 -:2 E4:2 G4:4","F4:2 -:2 F4:2 A4:2 -:2 F4:2 C5:4","E4:2 -:2 E4:2 F4:2 -:2 G4:2 B4:4","C5:4 A4:4 F4:8","E5:2 -:2 E5:2 F5:2 -:2 E5:2 G5:4","F5:2 -:2 F5:2 A5:2 -:2 F5:2 C6:4","B5:4 D6:4 B5:4 G5:4","F#5:4 A5:4 B5:8"])])
    s3=compose(6,[P(ch='C#m C#m A B C#m E F#m G#',bass='tick',dr=['tick']*7+['tfill'],v2='echo',env='pluck',lead=["C#5:2 G#5:2 E5:2 G#5:2 D#5:2 G#5:2 C#5:4","E5:2 G#5:2 C#6:2 G#5:2 B5:4 G#5:4","A5:6 E5:2 C#5:4 E5:4","F#5:6 D#5:2 B4:8","C#5:2 G#5:2 E5:2 G#5:2 D#5:2 G#5:2 E5:4","G#5:4 B5:4 ~E6:6 D#6:2","C#6:4 A5:4 F#5:4 A5:4","G#5:8 C6:4 D#6:4"]),
      P(ch='F#m G#m A E F#m G#m A G#',bass='drive',dr=['rock','rock','rock','tfill'],v2='harm',lead=["C#6:6 B5:2 A5:8","B5:6 A5:2 G#5:8","A5:4 G#5:4 E5:4 C#5:4","B5:8 G#5:4 E5:4","A5:4 C#6:4 ~F#6:6 E6:2","D#6:4 B5:4 G#5:8","C#6:4 E6:4 C#6:4 A5:4","G#5:12 -:4"]),
      P(ch='C#m D C#m D F#m D G# G#',bass='tick',dr=['tick']*7+['tfill'],v2='arp',lead=["G#5:12 E5:4","F#5:6 A5:2 D5:8","E5:4 G#5:4 ~C#6:8","D6:6 C#6:2 A5:8","F#5:4 A5:4 C#6:4 A5:4","D6:4 A5:4 F#5:8","G#5:3 C6:3 D#6:2 C6:4 G#5:4","D#5:2 G#5:2 C6:2 D#6:2 G#5:8"])])
    boss=compose(5,[P(ch='Dm Dm Eb A Dm Bb Gm A',bass='gallop',dr=['blast','blast','blast','bfill'],v2='stab',lead=["D5:2 D5:2 F5:2 D5:2 ~G#5:4 A5:4","A5:3 G#5:3 F5:2 D5:8","Eb5:2 Eb5:2 G5:2 Eb5:2 ~Bb5:4 G5:4","A5:6 G5:2 E5:4 C#5:4","D5:2 D5:2 F5:2 A5:2 ~D6:4 C6:4","Bb5:6 A5:2 F5:4 D5:4","G5:4 Bb5:4 D6:4 Bb5:4","A5:4 C#6:4 E6:8"]),
      P(ch='Gm Gm Dm Dm Eb Eb A A',bass='stomp',dr=['heavy','heavy','heavy','bfill'],v2='harm',lead=["D6:6 C6:2 Bb5:4 G5:4","Bb5:4 A5:4 G5:8","A5:6 F5:2 D5:4 F5:4","A5:12 -:4","G5:4 Bb5:4 ~Eb6:6 D6:2","Bb5:4 G5:4 Eb5:8","E5:4 G5:4 A5:4 C#6:4","E6:4 C#6:4 A5:8"])])
    title=compose(8,[P(ch='Dm Bb F C Dm Bb Gm A',bass='slow',dr=['none']*4+['soft']*4,v2='arp',env='soft',lead=["A4:4 D5:8 E5:4","F5:6 E5:2 D5:8","C5:4 F5:4 A5:8","G5:6 F5:2 E5:8","A4:4 D5:8 F5:4","A5:4 Bb5:4 F5:8","G5:6 F5:2 D5:4 Bb4:4","C#5:8 E5:4 A5:4"]),
      P(ch='Bb C Dm F Gm Dm A A',bass='pulse',dr=['march'],v2='harm',lead=["~D6:8 Bb5:4 F5:4","E5:4 G5:4 C6:8","A5:6 G5:2 F5:4 D5:4","C6:8 A5:8","Bb5:4 A5:4 G5:4 D5:4","F5:4 E5:4 D5:8","E5:4 A5:4 C#6:4 E6:4","A5:12 -:4"])])
    shop=compose(7,[P(ch='Fmaj7 Dm7 Gm7 C7 Fmaj7 Dm7 Gm7 C7',bass='walk',dr=['swing'],v2='stab',env='pluck',lead=["C5:3 A4:1 C5:4 E5:4 -:4","D5:3 C5:1 A4:4 F4:4 -:4","Bb4:3 D5:1 F5:4 D5:4 A5:4","G5:4 E5:4 C5:4 -:4","A5:3 G5:1 E5:4 C5:4 E5:4","F5:3 E5:1 C5:4 A4:8","Bb4:2 D5:2 F5:4 A5:4 G5:4","E5:6 C5:2 Bb4:4 -:4"]),
      P(ch='Bbmaj7 Am7 Gm7 F6 Bbmaj7 Am7 Gm7 C7',bass='walk',dr=['swing'],v2='harm',lead=["D5:4 F5:4 A5:6 F5:2","C5:4 E5:4 G5:8","Bb4:4 D5:4 F5:6 D5:2","C5:4 A4:4 F4:8","D5:4 F5:4 A5:4 D6:4","C6:6 A5:2 G5:4 E5:4","D5:2 F5:2 A5:2 F5:2 Bb5:4 G5:4","E5:8 -:8"])],swing=1)
    clear=compose(5,[P(ch='F G C',bass='pulse',dr=['march','fill','none'],v2='harm',lead=["F5:2 A5:2 C6:2 F5:2 A5:2 C6:2 F6:4","G5:2 B5:2 D6:2 B5:2 G6:8","~E6:16"])],loop=False)
    over=compose(9,[P(ch='Am F Dm E',bass='slow',dr=['none'],v2='pad',env='soft',lead=["E5:8 C5:4 A4:4","C5:8 A4:4 F4:4","A4:4 D5:4 F5:8","E5:6 D5:2 B4:8"])])
    end=compose(8,[P(ch='D A Bm G D A G A',bass='slow',dr=['soft'],v2='arp',env='soft',lead=["F#5:6 G5:2 A5:8","E5:6 F#5:2 C#5:8","D5:4 F#5:4 B5:8","A5:4 G5:4 D5:8","F#5:6 G5:2 A5:4 D6:4","C#6:6 B5:2 A5:8","B5:4 A5:4 G5:4 D5:4","E5:12 -:4"]),
      P(ch='G A F#m Bm G A D D',bass='pulse',dr=['march'],v2='harm',lead=["B5:6 A5:2 G5:8","C#6:6 B5:2 A5:8","A5:4 C#6:4 ~F#6:8","D6:4 C#6:4 B5:8","G5:4 B5:4 D6:4 B5:4","C#6:4 E6:4 A5:8","~D6:16","D6:8 -:8"])])
    ice=compose(7,[P(ch='Em G D A C G Am B',bass='pulse',dr=['soft']*3+['half'],v2='arp',env='soft',lead=["E5:6 F#5:2 G5:4 B5:4","D5:8 B4:4 G4:4","F#5:6 G5:2 A5:4 D5:4","C#5:8 E5:8","G5:6 E5:2 C5:4 G5:4","B5:8 A5:4 G5:4","C6:6 B5:2 A5:4 E5:4","D#5:8 F#5:8"]),
      P(ch='C D Em Em C D G B',bass='drive',dr=['rock','rock','rock','fill'],v2='echo',lead=["E6:6 D6:2 C6:4 G5:4","F#5:4 A5:4 D6:8","B5:6 A5:2 G5:4 E5:4","E5:2 G5:2 B5:2 E6:2 ~G6:8","E6:4 C6:4 G5:4 C6:4","D6:6 C6:2 A5:8","B5:4 D6:4 G6:8","F#6:6 D#6:2 B5:8"]),
      P(ch='Am Em Am Em F C B B',bass='half',dr=['half']*7+['fill'],v2='harm',env='pluck',lead=["A4:2 C5:2 E5:2 A5:2 C6:8","B5:2 G5:2 E5:2 B4:2 E5:8","A5:2 C6:2 E6:4 C6:4 A5:4","G5:4 E5:4 B4:8","F5:4 A5:4 C6:8","E5:4 G5:4 C6:6 B5:2","D#5:4 F#5:4 B5:8","A5:4 F#5:4 D#5:8"])])
    wreck=compose(6,[P(ch='Gm Gm Eb F Gm Cm D D',bass='stomp',dr=['heavy']*7+['hfill'],v2='stab',lead=["G4:3 Bb4:3 D5:4 C5:2 Bb4:2 G4:2","D5:6 C5:2 Bb4:8","G4:3 Bb4:3 Eb5:4 D5:2 C5:2 Bb4:2","A4:4 C5:4 F5:8","G5:3 F5:3 D5:4 Bb4:2 C5:2 D5:2","Eb5:6 D5:2 C5:4 G4:4","F#4:4 A4:4 D5:6 C5:2","D5:12 -:4"]),
      P(ch='Eb Bb F Gm Eb F D D',bass='gallop',dr=['rock2','rock2','rock2','fill'],v2='harm',lead=["G5:6 Bb5:2 G5:4 Eb5:4","F5:8 D5:4 Bb4:4","A5:6 C6:2 A5:4 F5:4","Bb5:4 G5:4 D5:8","Eb5:4 G5:4 Bb5:4 ~Eb6:4","C6:6 A5:2 F5:8","F#5:4 A5:4 C6:4 A5:4","D6:8 A5:4 F#5:4"])],swing=1)
    glow=compose(7,[P(ch='F G Em Am F G C C',bass='walk',dr=['swing'],v2='arp',lead=["A5:6 B5:2 C6:4 A5:4","B5:4 G5:4 D5:8","G5:6 A5:2 B5:4 E5:4","C6:4 B5:4 A5:8","F5:4 A5:4 C6:4 E6:4","D6:6 B5:2 G5:8","E6:4 D6:4 C6:4 G5:4","E5:8 -:8"]),
      P(ch='Dm Em F G Dm Em Am G',bass='drive',dr=['rock2','rock2','rock2','fill'],v2='echo',lead=["F5:4 A5:4 ~D6:8","E6:4 B5:4 G5:8","A5:3 C6:3 F6:2 E6:4 C6:4","D6:8 B5:4 G5:4","D5:4 F5:4 A5:4 C6:4","B5:6 G5:2 E5:8","C6:3 B5:3 A5:2 E5:4 A5:4","G5:4 B5:4 D6:8"])])
    heart=compose(6,[P(ch='Cm Ab Bb Gm Cm Ab Fm G',bass='drive',dr=['rock2']*7+['fill'],v2='arp',lead=["C5:3 Eb5:3 G5:4 F5:2 Eb5:2 D5:2","Eb5:6 C5:2 Ab5:8","D5:3 F5:3 Bb5:4 Ab5:2 G5:2 F5:2","G5:12 D5:4","C6:6 B5:2 G5:4 Eb5:4","Ab5:4 C6:4 ~Eb6:8","F5:4 Ab5:4 C6:6 Ab5:2","B5:8 D6:4 G5:4"]),
      P(ch='Ab Bb Cm Cm Fm Gm Ab G',bass='gallop',dr=['blast','blast','blast','bfill'],v2='harm',lead=["C6:6 Bb5:2 Ab5:4 Eb5:4","D6:6 C6:2 Bb5:4 F5:4","Eb6:8 D6:4 C6:4","G5:4 C6:4 ~G6:8","F6:6 Eb6:2 C6:4 Ab5:4","D6:4 Bb5:4 G5:8","Ab5:4 C6:4 Eb6:4 F6:4","G6:8 D6:4 B5:4"])])
    final=compose(5,[P(ch='Cm Db Cm Db Ab G Cm G',bass='gallop',dr=['blast','blast','blast','bfill'],v2='stab',lead=["C5:2 C5:2 G5:2 C5:2 ~Eb5:4 G5:4","Ab5:3 F5:3 Db5:2 F5:4 Ab5:4","G5:2 G5:2 C6:2 G5:2 ~Eb6:4 C6:4","Db6:6 C6:2 Ab5:8","C6:4 Eb6:4 Ab5:8","B5:4 D6:4 G6:8","Eb6:6 D6:2 C6:4 G5:4","D6:4 B5:4 G5:8"]),
      P(ch='Fm Fm Cm Cm Ab Bb G G',bass='stomp',dr=['heavy','heavy','heavy','bfill'],v2='harm',lead=["F5:4 Ab5:4 C6:6 Ab5:2","F6:6 Eb6:2 C6:8","Eb6:4 C6:4 G5:4 C6:4","G5:12 -:4","Ab5:4 C6:4 ~Eb6:8","F6:4 D6:4 Bb5:8","G5:2 B5:2 D6:2 F6:2 G6:8","F6:4 D6:4 B5:8"])])
    intro=compose(9,[P(ch='Am F C G Am F Dm E',bass='slow',dr=['none']*4+['soft']*4,v2='pad',env='soft',lead=["E5:12 D5:4","C5:12 A4:4","E5:6 G5:2 C5:8","D5:12 B4:4","A4:4 C5:4 E5:8","F5:6 E5:2 C5:8","D5:4 F5:4 A5:8","G#5:8 E5:8"]),
      P(ch='F G Am Am Dm E Am E',bass='pulse',dr=['march'],v2='harm',lead=["A5:8 C6:8","B5:6 G5:2 D5:8","C6:4 B5:4 A5:8","E5:4 A5:4 C6:8","D6:6 C6:2 A5:8","B5:4 G#5:4 E5:8","A5:12 E5:4","G#5:4 B5:4 E6:8"])])
    S=[s1,s2,ice,wreck,glow,s3,heart]
    o={'S%d'%(i+1):x for i,x in enumerate(S)}
    o.update(TITLE=title,INTRO=intro,BOSS=boss,FINAL=final,SHOP=shop,CLEAR=clear,OVER=over,END=end)
    return o
def sfx():
    def nz(seq,mode=None):   # noise channel
        o=bytearray(); l=None
        for n,v in seq:
            if n!=l: o.append(0xE0|n); l=n
            o.append(0xF0|v); o.append(0x38)
        o.append(0xFF); o.append(0); return bytes(o)
    def tn(seq):             # channel 2
        o=bytearray()
        for d,v in seq: o+=bytes([0xC0|d&15,0x40|d>>4,0xD0|v,0x38])
        o.append(0xDF); o.append(0); return bytes(o)
    return dict(SHOT=nz([(4,9),(4,12)]),
      BOOM=nz([(5,2),(5,3),(6,2),(6,3),(6,4),(6,6),(6,7),(6,9),(6,10),(6,12),(6,13)]),
      HIT=tn([(300,2),(420,2),(560,3),(700,4),(820,6),(900,9)]),
      PEARL=tn([(113,4),(113,6),(75,4),(75,6),(75,9),(75,12)]),
      PULSE=tn([(900-i*36,min(12,2+i//3)) for i in range(24)]),
      BIG=nz([(6,1+i//4) for i in range(48)]),
      TICK=nz([(4,4),(4,9)]),
      CLANK=tn([(60,3),(43,5),(60,7),(43,10)]),
      CORE=tn([(500,1),(330,2),(620,4),(760,7)]),
      CRUNCH=nz([(5,0),(6,0),(5,1),(6,1),(6,2),(5,3),(6,4),(6,5),(6,7),(6,9),(6,11),(6,13)]),
      ALARM=tn([(180,3)]*4+[(240,3)]*4+[(180,5)]*3+[(240,7)]*3),
      BUY=tn([(170,3),(170,5),(127,3),(127,5),(85,3),(85,5),(85,8),(85,11)]),
      NO=tn([(700,4),(700,4),(700,4),(900,4),(900,5),(900,8)]))
