"""Original soundtrack of Viaduct Zero: a small PSG arranger.
Lead = channel 0, bass + kick thump = channel 1, chords / harmony / echo = channel 2, drums = noise.
Gun and pick-up sounds borrow channel 2, so tune and bass never drop out."""
import math
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def midi(s):
    n=N[s[0]]; i=1
    while s[i] in '#b': n+=1 if s[i]=='#' else -1; i+=1
    return n+12*(int(s[i:])+1)
def chord(s):
    r=N[s[0]]; i=1
    if len(s)>1 and s[1] in '#b': r+=1 if s[1]=='#' else -1; i=2
    q=s[i:]; return r%12,{'':[0,4,7],'m':[0,3,7],'7':[0,4,10],'s':[0,5,7]}[q]
def per(m): return max(1,min(1023,int(round(3579545/(32*440*2**((m-69)/12))))))
def tone(ch,p): p=max(1,min(1023,int(round(p)))); return [0x80|ch<<5|(p&15),0x40|(p>>4)]
def vol(ch,v): return [0x90|ch<<5|(15-max(0,min(15,int(v))))]
def notes(bars):
    ev=[]
    for i,b in enumerate(bars):
        t=0
        for k in b.split():
            n,l=k.split(':'); l=int(l); ev.append((i*16+t,l,None if n=='r' else midi(n))); t+=l
        assert t==16,(b,t)
    return ev
# drum patterns: k kick, s snare, h hat, o open hat, t tom
DR={'main':'k.h.s.h.k.k.s.ho','drive':'k.hhs.hkk.hhs.hs','half':'k...h...s...h.h.','fill':'k.s.k.s.ststssss','none':'.'*16,
    'desert':'k..hs.k.k..ht.t.','tide':'k.h.h.k.s.h.h.h.','forge':'k.ksk.hsk.ksk.ss','boss':'k.k.s.kkk.k.s.ss','hats':'h.h.h.h.h.h.h.hh'}
# bass patterns: 0 root, 5 fifth, 8 octave, . hold, - rest
BS={'pump':'0.0.8.0.0.0.8.5.','drive':'0.080.080.080.58','long':'0.......0...5...','desert':'0..0..8.0..5..8.','tide':'0...5...8...5...',
    'forge':'0.0.-.0.8.0.0.5.','boss':'0.00805.0.008.50','octave':'0.8.0.8.0.8.0.8.','hold':'0...............'}
def render(secs,groove):
    """secs: dicts with ch(ords), mel, bass, dr, two(second voice mode), fill"""
    fr=[]; tt=0
    for S in secs:
        B=len(S['ch']); ev=notes(S['mel']) if S.get('mel') else []
        on={t:(l,m) for t,l,m in ev}; pit=[None]*(B*16)
        for t,l,m in ev:
            for q in range(l): pit[t+q]=m
        nt=None; age=0; left=0; bn=None; ba=0; da=99; dk='.'; dv=0; ka=9; en=None; ea=0
        for st in range(B*16):
            bar,p=divmod(st,16); cs=S['ch'][bar].split('/'); r,iv=chord(cs[p*len(cs)//16]); spd=groove[tt%len(groove)]; tt+=1
            br=33+((r-33)%12);  br+=12 if br<45 else 0          # 109 Hz is the lowest note the chip can play
            if st in on: left,nt=on[st]; age=0
            bp=BS[S.get('bass','pump')][p]
            if S.get('bass')=='none': bp='-' 
            if bp in '058': bn=br+{'0':0,'5':7,'8':12}[bp]; ba=0
            elif bp=='-': bn=None
            pat=DR['fill'] if S.get('fill') and bar==B-1 else DR[S.get('dr','main')]
            if pat[p]!='.': dk=pat[p]; da=0; ka=0 if dk=='k' else 9
            two=S.get('two','arp')
            if two=='echo' and st>=3 and pit[st-3]!=en: en=pit[st-3]; ea=0
            for f in range(spd):
                w={}
                # lead: quick attack, singing sustain, delayed vibrato, short release
                if S.get('run'):                                  # broken-chord run instead of a tune
                    q=[0,1,2,3,2,1,3,2][(st)%8]; m=60+((r-60)%12)+(iv+[12])[q]+S.get('up',0)
                    w['t0']=tone(0,per(m)); w['v0']=vol(0,[12,11,9,8,7,6,5,4,4][f]-(2 if st%2 else 0))
                elif nt is None: w['v0']=vol(0,0)
                else:
                    v=[11,13,13,12,12,11][age] if age<6 else max(8,11-(age-6)//10); rem=left*sum(groove)/len(groove)-age
                    if rem<4: v=min(v,2*max(0,int(rem)))
                    q=per(nt)
                    if age<2 and S.get('scoop',1): q*=1.02
                    if age>14: q+=math.sin((age-14)*2*math.pi/11)*max(.6,q*.007)
                    w['t0']=tone(0,q); w['v0']=vol(0,v)
                age+=1
                # bass, with a falling thump under each kick
                if ka<3: w['t1']=tone(1,[per(64),per(55),per(47)][ka]); w['v1']=vol(1,14)
                elif bn is None: w['v1']=vol(1,0)
                else: w['t1']=tone(1,per(bn)); w['v1']=vol(1,max(7 if S.get('bass')!='long' else 9,13-ba//2))
                ka+=1; ba+=1
                # second voice
                fx=sum(groove[(tt-1-i)%len(groove)] for i in range(1,p%4+1))+f      # frames since the beat
                if two=='arp':
                    m=48+((r-48)%12)+12+(iv+[12])[(fx//2)%4]; w['t2']=tone(2,per(m)); w['v2']=vol(2,[9,8,8,7,7,6,6,5][min(7,fx//3)])
                elif two=='stab':
                    m=60+((r-60)%12)+iv[(fx//2)%3]; w['t2']=tone(2,per(m)); w['v2']=vol(2,(9-f) if p%4==2 else 0)
                elif two=='harm':
                    if nt is None: w['v2']=vol(2,0)
                    else:
                        c=[x for x in range(nt-10,nt-2) if (x-r)%12 in iv]; m=c[-1]; w['t2']=tone(2,per(m)); w['v2']=vol(2,max(5,9-age//8) if left*sum(groove)/len(groove)-age>3 else 2)
                elif two=='echo':
                    if en is None: w['v2']=vol(2,0)
                    else: w['t2']=tone(2,per(en)+1); w['v2']=vol(2,max(3,7-ea//5)); ea+=1
                else: w['v2']=vol(2,0)
                # drums
                if da==0: w['n']=[{'k':0xE6,'s':0xE5,'h':0xE4,'o':0xE4,'t':0xE6}[dk]]
                if dk=='s' and da==3: w['n']=[0xE4]
                env={'k':[12,9,5,2],'s':[13,12,10,8,6,5,3,2,1],'h':[7,4,1],'o':[8,7,6,5,4,3,2,1],'t':[12,11,9,7,5,3],'.':[0]}[dk]
                w['v3']=vol(3,env[da] if da<len(env) else 0); da+=1
                fr.append(w)
    return fr
def stream(intro,loop,loops=True):
    out=[]; cur={}; pend=0
    def fl():
        nonlocal pend
        while pend: k=min(pend,8); out.append(0x38+k-1); pend-=k
    for part in (intro,loop):
        fl()
        if part is loop and loops: out.append(0x01)
        cur.clear()                                              # the loop point must set every register again
        for w in part:
            b=[]
            for k in('t0','v0','t1','v1','t2','v2','n','v3'):
                if k in w and (k=='n' or cur.get(k)!=w[k]):
                    if k[0]=='t' and k in cur and cur[k][1]==w[k][1]: b+=w[k][:1]   # same high bits: one byte is enough
                    else: b+=w[k]
                    cur[k]=w[k]
            if b: fl(); out.extend(b)
            pend+=1
    fl()
    if not loops: out.extend(vol(0,0)+vol(1,0)+vol(2,0)+vol(3,0))
    out.append(0); return out
def compress(d):
    out=[];lit=[];i=0;idx={}
    while i<len(d):
        best=0;bo=0
        for o in idx.get(tuple(d[i:i+4]),[]):
            l=0
            while l<51 and i+l<len(d) and o+l<len(out) and lit[o+l] and out[o+l]==d[i+l] and d[i+l]>1: l+=1
            if l>best: best,bo=l,o
        if best>=4: out+=[0x08+best-4,bo&255,bo>>8]; lit+=[False]*3; i+=best
        else:
            out.append(d[i]);lit.append(True);i+=1;n=len(out)
            if n>=4 and all(lit[n-4:]): idx.setdefault(tuple(out[n-4:]),[]).append(n-4)
    return out
def s(ch,mel=None,**k): return dict(ch=ch.split(),mel=mel,**k)
# ------------------------------------------------------------------ the tunes
TA=["A4:4 C5:4 E5:6 D5:2","C5:6 A4:2 F4:8","G4:4 C5:4 E5:4 G5:4","D5:12 r:4","A5:6 G5:2 E5:4 C5:4","F5:6 E5:2 C5:4 A4:4","D5:4 F5:4 A5:6 F5:2","E5:8 G#5:4 r:4"]
TB=["A5:6 C6:2 A5:4 F5:4","B5:6 D6:2 B5:4 G5:4","G5:4 B5:4 E5:8","C6:6 B5:2 A5:8","F5:4 A5:4 C6:6 A5:2","D6:6 C6:2 B5:4 G5:4","C#6:12 B5:2 C#6:2","A5:12 r:4"]
Ta="Am F C G Am F Dm E"
Z1A=["D5:3 F5:3 A5:2 G5:4 F5:2 E5:2","F5:3 E5:3 D5:2 A4:6 r:2","Bb4:3 D5:3 F5:2 E5:4 D5:2 F5:2","E5:6 G5:2 C5:4 E5:4","D5:3 F5:3 A5:2 C6:4 A5:4","G5:3 F5:3 E5:2 F5:6 r:2","Bb5:3 A5:3 F5:2 G5:4 F5:4","E5:4 G5:4 A5:6 r:2"]
Z1B=["Bb5:6 A5:2 G5:4 D5:4","E5:4 G5:4 C6:6 Bb5:2","A5:6 G5:2 F5:4 C5:4","D5:3 F5:3 Bb5:2 A5:4 F5:4","G5:6 F5:2 D5:4 G5:4","A5:4 G5:2 E5:2 C#5:4 E5:4","D5:12 r:4","A4:2 D5:2 F5:2 A5:2 D6:6 r:2"]
Z2A=["E5:4 F5:2 E5:2 D5:2 E5:6","B4:3 C5:1 B4:4 G#4:4 B4:4","A4:4 C5:4 F5:6 E5:2","E5:10 r:6","G#5:4 A5:2 G#5:2 F5:2 E5:6","A5:3 B5:1 C6:4 A5:4 E5:4","F5:3 E5:3 D5:2 C5:4 A4:4","B4:4 G#4:4 E4:6 r:2"]
Z2B=["C6:6 B5:2 A5:8","B5:6 A5:2 G5:8","A5:4 G5:2 F5:2 C5:4 F5:4","E5:6 F5:2 G#5:8","D5:3 F5:3 A5:2 D6:6 C6:2","C6:3 A5:3 E5:2 C5:8","F5:2 E5:2 F5:2 A5:2 C6:4 A5:4","B5:8 G#5:4 r:4"]
Z3A=["F#5:6 E5:2 D5:4 B4:4","D5:8 r:2 B4:2 D5:2 G5:2","F#5:6 G5:2 A5:4 F#5:4","E5:12 r:4","B5:6 A5:2 F#5:4 D5:4","G5:8 F#5:4 E5:4","E5:4 G5:4 B5:6 A5:2","A#5:8 F#5:4 r:4"]
Z3B=["B4:2 D5:2 G5:4 F#5:4 D5:4","C#5:2 E5:2 A5:4 G5:4 E5:4","D5:2 F#5:2 B5:4 A5:4 F#5:4","A5:12 F#5:2 A5:2","B5:4 D6:4 B5:4 G5:4","C#6:6 A5:2 E5:8","A#5:4 C#6:4 F#5:8","B5:12 r:4"]
Z4A=["C5:2 C5:1 r:1 Eb5:2 F5:2 F#5:4 F5:2 Eb5:2","C5:2 C5:1 r:1 Bb4:2 C5:2 G4:6 r:2","Ab4:2 C5:2 Eb5:4 F5:2 Eb5:2 C5:4","D5:4 B4:4 G4:4 B4:4","C5:2 C5:1 r:1 Eb5:2 G5:2 Ab5:4 G5:2 F5:2","G5:6 F5:2 Eb5:4 Bb4:4","C5:2 Eb5:2 Ab5:4 G5:4 F5:4","G5:12 r:4"]
Z4B=["Ab5:6 G5:2 F5:4 C5:4","G5:6 F5:2 Eb5:8","C6:6 Bb5:2 Ab5:4 Eb5:4","Bb5:6 Ab5:2 G5:8","Ab5:3 G5:3 F5:2 C6:8","G5:3 F5:3 Eb5:2 C5:8","D5:4 F#5:4 A5:4 C6:4","B5:8 D6:4 r:4"]
BO=["E5:2 r:1 E5:1 G5:2 E5:2 Bb5:4 A5:2 G5:2","E5:2 r:1 E5:1 D5:2 E5:2 B4:6 r:2","F5:2 r:1 F5:1 A5:2 F5:2 C6:4 B5:2 A5:2","F5:4 A5:4 C6:6 r:2","E6:2 D6:2 B5:2 G5:2 E5:4 G5:4","B5:2 A5:2 G5:2 E5:2 D5:4 E5:4","F5:2 Bb5:2 D6:4 Bb5:4 F5:4","F#5:2 B5:2 D#6:4 F#6:4 r:4"]
WI=["G4:2 C5:2 E5:2 G5:2 C6:6 r:2","D6:4 Bb5:4 C6:8","A5:6 G5:2 F5:4 A5:4","B5:6 A5:2 G5:4 D5:4","C6:4 B5:2 A5:2 E5:8","F5:4 A5:4 C6:8","D6:4 C6:2 B5:2 G5:4 B5:4","C6:16"]
OV=["E5:6 D5:2 C5:4 A4:4","A4:8 C5:4 F5:4","F5:4 D5:4 E5:4 G#4:4","A4:16"]
z1="Dm Dm Bb C Dm Dm Bb C"; z2="E E F E E Am F E"; z3="Bm G D A Bm G Em F#"; z4="Cm Cm Ab G Cm Eb Ab G"
IN=["A4:8 D5:4 F5:4","F5:6 E5:2 D5:8","G4:4 Bb4:4 D5:6 C5:2","C#5:12 r:4","A5:6 G5:2 F5:4 D5:4","Bb5:8 A5:4 F5:4","G5:4 E5:4 C5:4 E5:4","A5:4 G5:4 E5:4 C#5:4"]
EA=["D5:3 F#5:3 A5:2 G5:4 F#5:2 E5:2","D5:6 B4:2 G4:4 B4:4","C#5:3 E5:3 A5:2 G5:4 E5:4","F#5:12 r:4","B5:6 A5:2 F#5:4 D5:4","G5:4 B5:4 D6:6 B5:2","A5:6 B5:2 C#6:4 E6:4","D6:12 r:4"]   # zone 1's theme, turned major
EB=["B5:6 A5:2 G5:4 D5:4","C#6:6 B5:2 A5:4 E5:4","A5:6 G5:2 F#5:4 C#5:4","F#5:4 B5:4 D6:8","E5:4 G5:4 B5:6 G5:2","D6:6 B5:2 G5:8","A5:4 C#6:4 E6:4 C#6:4","D6:16"]
iC="Dm Bb Gm A Dm Bb C A"
SONGS={
 'mus_intro':([],[s(iC,IN,bass='long',dr='none',two='arp'),s(iC,IN,bass='drive',dr='drive',two='harm',fill=1)],[7]),
 'mus_end':([],[s("D G A D Bm G A D",EA,bass='long',dr='half',two='arp'),s("G A F#m Bm Em G A D",EB,bass='octave',dr='main',two='harm',fill=1)],[7]),
 'mus_title':([s("Am F",dr='hats',bass='hold')],[s(Ta,TA,bass='long',dr='half',two='arp'),s("F G Em Am F G A A",TB,bass='octave',dr='main',two='harm',fill=1)],[7]),
 'mus_z1':([s("Dm Dm Bb C",dr='main',bass='pump',two='arp',fill=1)],
   [s(z1,Z1A,bass='pump',dr='main'),s(z1,Z1A,bass='drive',dr='drive',two='harm',fill=1),s("Gm C F Bb Gm A Dm Dm",Z1B,bass='octave',dr='drive',fill=1),s("Dm C Bb A",run=1,bass='long',dr='half',two='stab',fill=1)],[6]),
 'mus_z2':([s("E F",dr='desert',bass='desert',two='stab')],
   [s(z2,Z2A,bass='desert',dr='desert',two='echo'),s("Am G F E Dm Am F E",Z2B,bass='octave',dr='main',two='arp',fill=1),s("E F Dm E",run=1,bass='desert',dr='desert',two='stab',fill=1)],[7]),
 'mus_z3':([s("Bm G",dr='hats',bass='long')],
   [s(z3,Z3A,bass='tide',dr='tide',two='arp'),s("G A Bm D G A F# Bm",Z3B,bass='octave',dr='main',two='harm',fill=1),s("Bm G Em F#",run=1,bass='long',dr='half',two='stab',fill=1)],[7,6]),
 'mus_z4':([s("Cm Cm",dr='forge',bass='forge',two='stab',fill=1)],
   [s(z4,Z4A,bass='forge',dr='forge',two='stab'),s("Fm Cm Ab Eb Fm Cm D G",Z4B,bass='drive',dr='drive',two='arp',fill=1),s("Cm Bb Ab G",run=1,bass='forge',dr='forge',two='stab',fill=1)],[6,5]),
 'mus_boss':([s("Em",dr='fill',bass='boss',two='stab')],[s("Em Em F F Em Em Bb B",BO,bass='boss',dr='boss',two='stab',fill=1),s("Em F G F",run=1,up=12,bass='drive',dr='boss',two='stab',fill=1)],[5]),
 'mus_win':([s("C Bb/C",WI[:2],bass='pump',dr='main',two='harm')],[s("F G Am F G C",WI[2:],bass='octave',dr='main',two='harm')],[5]),
 'mus_over':([],[s("Am F Dm/E Am",OV,bass='hold',dr='none',two='arp')],[9])}
def build():
    raw={}; packed={}; info={}
    for k,(i,l,g) in SONGS.items():
        a,b=render(i,g),render(l,g); raw[k]=stream(a,b,k!='mus_over'); packed[k]=compress(raw[k]); info[k]=(len(a),len(b))
    return raw,packed,info
if __name__=='__main__':
    r,p,n=build()
    for k in r: print(k,'intro/loop s',round(n[k][0]/60,1),round(n[k][1]/60,1),'raw',len(r[k]),'packed',len(p[k]))
    print(sum(map(len,p.values())))
    # strong beats: how often does the tune sit on a chord tone?
    for k,(i,l,g) in SONGS.items():
        h=t=0
        for S in l:
            if not S.get('mel'): continue
            for st,ln,m in notes(S['mel']):
                if m and st%8==0:
                    cs=S['ch'][st//16].split('/'); rr,iv=chord(cs[st%16*len(cs)//16]); t+=1; h+=(m-rr)%12 in iv
        print(k,'chord tones on strong beats',h,'/',t)
