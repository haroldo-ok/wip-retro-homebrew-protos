"""KILNSTRIDERS soundtrack: original compositions. Notation: NOTE:length in 16ths, r = rest, | = bar."""
NAMES={'C':0,'C#':1,'D':2,'D#':3,'E':4,'F':5,'F#':6,'G':7,'G#':8,'A':9,'Bb':10,'B':11}
def midi(n):return 12*(int(n[-1])+1)+NAMES[n[:-1]]
def line(s):
    o=[]
    for b,bar in enumerate(s.split('|')):
        n=0
        for t in bar.split():
            a,l=t.split(':');l=int(l);o+=[(0 if a=='r' else midi(a),l)]+[None]*(l-1);n+=l
        assert n==16,(b+1,n,bar)
    return o
def chords(s):
    o=[]
    for c in s.split():
        q='m' if c.endswith('m') else '';r=NAMES[c[:-1] if q else c];o.append((r,(0,3,7) if q else (0,4,7)))
    return o
# bass: semitones above the root ('.' hold, '-' cut); arp: chord-tone index
B={'drive':'0 . 0 0 12 . 0 . 0 . 0 0 12 . 7 .','bounce':'0 . . 0 . . 7 . 0 . . 12 . . 7 .','sway':'0 . . . - . 0 . 7 . . . 12 . 7 .',
   'hammer':'0 0 . 0 0 . 0 1 0 0 . 0 12 . 1 .','long':'0 . . . . . . . 7 . . . 12 . . .','walk':'0 . 0 . 7 . 7 . 12 . 12 . 7 . 0 .'}
A={'roll':'0 1 2 3 2 1 2 3 0 1 2 3 2 1 2 3','lilt':'0 . 2 3 . 2 1 . 3 . 2 1 . 2 3 .','drip':'3 . . 2 . . 4 . . 1 . . 3 . 2 .','saw':'0 2 0 3 0 2 0 4 0 2 0 3 0 4 3 2','bell':'2 . 3 . 4 . 3 . 2 . 3 . 5 . 4 .'}
D={'stomp':'k.h.s.hkk.hks.h.','break':'k.hhs.hkh.k.s.oh','breeze':'k.hks.h.hkh.s.ho','cool':'k..h..h.s..h.kh.','night':'k.h.h.hks.h.h.o.','forge':'k.kks.khk.kks.kk','anvil':'k.s.k.sk.ks.k.ss','soft':'k...h...s...h...','tick':'h...h...h...h.h.','fill':'k.h.s.ssk.sss.ss','none':'................'}
G1='D5:3 F5:3 A5:2 G5:2 F5:2 E5:2 F5:2|C5:3 A4:3 C5:2 F5:4 E5:2 C5:2|E5:3 G5:3 C6:2 B5:2 G5:2 E5:2 C5:2|D5:6 r:2 B4:2 D5:2 G5:4|A5:3 D6:3 C6:2 A5:4 F5:2 G5:2|A5:3 G5:3 F5:2 C5:4 F5:2 A5:2|G5:4 E5:2 G5:2 C6:4 B5:2 G5:2|A5:6 r:2 C#5:2 E5:2 A5:4'
G2='D5:2 D5:2 F5:4 Bb5:4 A5:2 F5:2|E5:2 E5:2 G5:4 C6:4 Bb5:2 G5:2|A5:6 F5:2 D5:4 F5:4|A5:2 G5:2 F5:2 E5:2 D5:4 r:4|Bb5:4 A5:2 Bb5:2 D6:4 Bb5:4|C6:4 Bb5:2 C6:2 E6:4 C6:4|C#6:6 A5:2 E5:4 A5:4|C#6:2 B5:2 A5:2 G5:2 E5:8'
S1='B5:3 D6:3 B5:2 G5:4 A5:4|A5:3 F#5:3 D5:2 F#5:4 A5:4|G5:3 B5:3 E6:2 D6:4 B5:4|C6:6 B5:2 G5:4 E5:4|D5:3 G5:3 B5:2 D6:6 E6:2|D6:3 A5:3 F#5:2 A5:8|E6:3 D6:3 C6:2 B5:4 G5:4|A5:8 r:2 D5:2 F#5:2 A5:2'
S2='E5:4 G5:4 B5:6 A5:2|F#5:4 B5:4 D6:6 B5:2|C6:3 B5:3 G5:2 E5:4 G5:4|D5:6 G5:2 B5:8|C6:3 A5:3 E5:2 C6:4 D6:4|E6:6 D6:2 B5:8|G5:3 C6:3 E6:2 D6:4 C6:4|D6:4 C6:2 A5:2 F#5:4 D5:4'
N1='r:2 C#5:2 F#5:4 A5:2 G#5:6|r:2 F#5:2 E5:4 C#5:8|r:2 A5:2 F#5:4 D5:2 E5:2 F#5:4|G#5:6 E5:2 B4:8|r:2 C#5:2 F#5:4 A5:2 B5:2 C#6:4|B5:2 A5:2 F#5:4 E5:2 F#5:6|D6:4 C#6:2 B5:2 F#5:8|F5:6 G#5:2 C#5:8'
N2='F#5:6 A5:2 D6:8|E6:4 B5:4 G#5:8|G#5:2 B5:2 C#6:4 E6:4 C#6:4|A5:12 r:4|D6:6 C#6:2 A5:4 F#5:4|B5:6 A5:2 G#5:4 E5:4|F5:4 G#5:4 C#6:4 B5:4|G#5:8 F5:4 C#5:4'
C1='E5:2 r:1 E5:1 F5:2 E5:2 G5:2 F5:2 E5:4|B5:4 A5:2 G5:2 F5:2 G5:2 E5:4|A5:2 r:1 A5:1 C6:2 A5:2 F5:4 C5:4|G5:4 F5:4 E5:8|E5:2 r:1 E5:1 F5:2 E5:2 G5:2 A5:2 B5:4|D6:4 B5:4 G5:4 B5:4|C6:4 A5:2 F5:2 A5:4 C6:4|B5:4 F#5:4 D#5:8'
C2='C6:6 B5:2 A5:4 E5:4|A5:6 G5:2 F5:4 C6:4|B5:6 D6:2 G5:8|E6:4 D6:4 B5:8|E6:4 C6:4 A5:4 C6:4|F6:6 E6:2 C6:8|D#6:8 B5:8|F#5:4 A5:4 B5:4 D#6:4'
T1='A5:6 E5:2 A5:4 C6:4|C6:6 A5:2 F5:8|G5:6 E5:2 G5:4 C6:4|D6:8 B5:4 G5:4|E6:6 D6:2 C6:4 A5:4|C6:4 A5:4 F5:4 A5:4|B5:6 C6:2 D6:8|E6:4 D6:4 B5:4 G#5:4'
E1='E5:4 G5:4 C6:8|B5:6 A5:2 G5:8|C6:4 B5:2 A5:2 E5:8|A5:4 G5:2 F5:2 C6:8|E6:6 D6:2 C6:8|D6:4 B5:4 G5:8|A5:4 C6:4 F5:8|B5:4 D6:4 G5:8'
X1='C5:3 D#5:3 G5:2 F#5:2 G5:2 C6:4|Bb5:4 G5:4 D#5:4 D5:2 C5:2|C6:3 G#5:3 D#5:2 G#5:4 C6:4|B5:4 D6:4 G5:8|G#5:3 C6:3 F6:2 D#6:4 C6:4|G5:6 D#5:2 C5:8|D#6:4 C6:4 G#5:4 C6:4|D6:6 B5:2 G5:8'
X2='F5:2 F5:2 G#5:4 C6:8|G5:2 G5:2 C6:4 D#6:8|D#6:4 C6:2 D#6:2 G#5:8|D6:4 B5:2 D6:2 G5:8|C6:4 G#5:4 F5:4 G#5:4|C6:4 G5:4 D#5:8|B5:4 D6:4 F6:4 D6:4|G5:8 B5:8'
# section: melody|None, chords, bass, 3rd voice (arp name, 'harm' or 'echo'), drums
SONGS={
'mus_glaze':(6,[(None,'Dm Dm Bb C','drive','roll','stomp'),(G1,'Dm F C G Dm F C A','drive','roll','stomp'),(G1,'Dm F C G Dm F C A','drive','echo','break'),(G2,'Bb C Dm Dm Bb C A A','walk','harm','stomp'),(None,'Dm C Bb A','long','bell','tick')]),
'mus_salt':(7,[(None,'G C G D','bounce','lilt','tick'),(S1,'G D Em C G D C D','bounce','lilt','breeze'),(S2,'Em Bm C G Am Em C D','walk','harm','breeze'),(S1,'G D Em C G D C D','bounce','echo','breeze')]),
'mus_night':(8,[(None,'F#m F#m D E','sway','drip','cool'),(N1,'F#m F#m D E F#m F#m Bm C#','sway','drip','cool'),(N2,'D E C#m F#m D E C# C#','bounce','roll','night'),(N1,'F#m F#m D E F#m F#m Bm C#','sway','echo','night')]),
'mus_crucible':(5,[(None,'Em Em F Em','hammer','saw','anvil'),(C1,'Em Em F Em Em G F B','hammer','saw','forge'),(C1,'Em Em F Em Em G F B','hammer','harm','forge'),(C2,'Am F G Em Am F B B','drive','roll','anvil'),(None,'Em F Em F','hammer','saw','tick')]),
'mus_title':(8,[(None,'Am F','long','bell','none'),(T1,'Am F C G Am F G E','long','bell','soft'),(T1,'Am F C G Am F G E','walk','harm','cool')]),
'mus_ending':(8,[(E1,'C G Am F C G F G','long','bell','soft'),(E1,'C G Am F C G F G','long','harm','soft')]),
'mus_boss':(5,[(None,'Cm Cm G# G','hammer','bell','anvil'),(X1,'Cm Cm G# G Fm Cm G# G','drive','saw','forge'),(X1,'Cm Cm G# G Fm Cm G# G','drive','harm','forge'),(X2,'Fm Cm G# G Fm Cm G G','walk','roll','anvil')]),
}
