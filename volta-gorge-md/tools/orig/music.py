# Original tunes for VOLTA GORGE -> PSGlib streams
def midi(n): return 440*2**((n-69)/12)
def tone(n):
    return max(1,min(1023,round(3579545/(32*midi(n)))))
class Song:
    def __init__(s): s.f=[]   # per frame: ([n0,n1,n2],[v0..v3],noise)
    def psg(s,loop=True):
        out=bytearray(b'\x01' if loop else b'');pt=[None]*3;pv=[None]*4;pn=None;wait=0
        def flush():
            nonlocal wait
            while wait>0:
                k=min(wait,8);out.append(0x38+k-1);wait-=k
        for t,v,n in s.f:
            b=bytearray()
            for c in range(3):
                if t[c] is not None and v[c]<15 and t[c]!=pt[c]:
                    b.append(0x80|c<<5|t[c]&15);b.append(0x40|t[c]>>4);pt[c]=t[c]
            if n is not None and v[3]<15 and n!=pn: b.append(0xE0|n);pn=n
            for c in range(4):
                if v[c]!=pv[c]: b.append(0x90|c<<5|v[c]);pv[c]=v[c]
            if b: flush();out+=b
            wait+=1
        flush();out.append(0);return bytes(out)
def compose(spd,chords,mel,bassp,arp,drum,reps=1,lead=1):
    s=Song();step=0
    for rep in range(reps):
      for bar,(root,minor) in enumerate(chords):
        tri=[0,3 if minor else 4,7,12];m=mel[bar%len(mel)].split();assert len(m)==16,(bar,len(m))
        for st in range(16):
            tok=m[st]
            if tok not in('.','-'): cur=int(tok);age=0
            if tok=='.': cur=None
            b=bassp[st];d=drum[st]
            for fr in range(spd):
                # lead: soft vibrato + decay
                if cur is not None:
                    t0=tone(cur);t0+=(1 if (age//4)%2 else 0) if age>12 else 0;v0=min(9,(1 if lead else 3)+age//7)
                    age+=1
                else: t0,v0=None,15
                a=arp[(st*spd+fr)//3%len(arp)] if lead else arp[st%len(arp)]
                t1=tone(root+12+tri[a%4]+(12 if a>3 else 0));v1=6+(fr*3)//spd
                if b!='.': t2=tone(root-12+{'0':0,'7':7,'8':12,'5':5}[b]) if root-12>=45 else tone(root+{'0':0,'7':7,'8':12,'5':5}[b]);v2=2+fr*3//spd
                else: t2,v2=None,15
                n=None;v3=15
                if d=='k': n=4+2 if False else 6;v3=1+fr*3;t=0
                if d=='k' and fr<3: t2,v2=[tone(57),tone(50),tone(45)][fr],0
                if d=='s': n=5;v3=1+fr*2
                if d=='h': n=4;v3=6+fr*3
                s.f.append(([t0,t1,t2],[v0,v1,v2,min(15,v3)],n))
    return s
Am,F,G,C,Dm,Em,E7,Bb,Gm,D,A,Bm=(57,1),(53,0),(55,0),(60,0),(50,1),(52,1),(52,0),(58,0),(55,1),(50,0),(57,0),(59,1)
title=compose(8,[Dm,Dm,Bb,C,Dm,Gm,Bb,A]*1,[
 "74 - - . 77 - - . 76 - 74 - 69 - - -","74 - - . 77 - 79 - 81 - - - - - . .","82 - - 81 - - 77 - 74 - - - 77 - - -","79 - - 76 - - 72 - 76 - - - 79 - - -",
 "81 - - . 86 - - . 84 - 81 - 77 - - -","82 - 81 - 79 - 77 - 79 - - - 74 - - -","77 - - 74 - - 70 - 74 - 77 - 82 - - -","81 - - - - - 80 - 81 - - - - - . ."],
 "0..0..0.0..0.8.7",[0,2,1,3],"k...h...s...h.h.",2)
r1=compose(6,[Am,Am,F,G,Am,Am,F,Em,C,G,Dm,Am,F,G,Em,E7],[
 "69 . 69 72 - 76 - . 74 - 72 - 69 - - .","69 . 69 72 - 76 - . 79 - 76 - 74 - - .","77 - . 76 - . 72 - 69 - 72 - 77 - 76 -","74 - . 71 - . 67 - 71 - 74 - 79 - - .",
 "81 - . 76 - . 72 - 76 - 74 - 72 - 69 -","69 . 72 . 74 . 76 . 79 - 76 - 81 - - .","84 - 81 - 77 - 81 - 84 - - - 83 - 81 -","83 - - - 79 - - - 76 - - - . . . .",
 "76 - - 79 - - 84 - 83 - 79 - 76 - - -","74 - - 79 - - 83 - 81 - 79 - 74 - - -","77 - - 81 - - 86 - 84 - 81 - 77 - - -","76 - 81 - 84 - 81 - 76 - 72 - 69 - - .",
 "72 - 77 - 81 - 77 - 84 - 81 - 77 - 72 -","74 - 79 - 83 - 79 - 86 - 83 - 79 - 74 -","88 - - 86 - - 83 - 79 - - 83 - - 76 -","80 - 83 - 88 - 83 - 80 - 76 - 71 - 68 -"],
 "00.80.0.00.80.7.",[0,1,2,3,2,1],"k.h.s.h.k.k.s.hh")
r2=compose(7,[C,C,Am,Am,F,F,G,G,Dm,G,Em,Am,F,G,C,G],[
 "76 - . 79 - . 84 - 83 - - - 79 - - -","76 - . 79 - . 86 - 84 - - - . . . .","81 - . 84 - . 88 - 86 - 84 - 81 - - -","79 - 81 - 76 - 72 - 76 - - - . . . .",
 "77 - . 81 - . 84 - 81 - 77 - 72 - - -","77 - 79 - 81 - 84 - 89 - - - 86 - - -","83 - - . 86 - - . 91 - - . 86 - - .","83 - 81 - 79 - 77 - 74 - - - 71 - - -",
 "74 . 77 . 81 . 77 . 86 - 84 - 81 - 77 -","79 . 83 . 86 . 83 . 91 - 88 - 86 - 83 -","88 - - - 83 - - - 79 - - - 76 - - -","81 - 79 - 76 - 72 - 69 - - - . . . .",
 "72 - 77 - 81 - - - 84 - 81 - 77 - - -","74 - 79 - 83 - - - 86 - 83 - 79 - - -","84 - - 79 - - 76 - 79 - - 84 - - 88 -","86 - - - - - - - 83 - 79 - 74 - 71 -"],
 "0..80..70..80.7.",[0,2,3,4,3,2],"k.hhs.h.k.hks.h.")
r3=compose(5,[Em,Em,Em,Em,C,D,Em,Em,Am,Am,Em,Em,C,D,Bm,Bm],[
 "64 . 64 . 67 - 64 . 71 - 70 - 67 - 64 .","64 . 64 . 67 - 64 . 74 - 71 - 67 - 64 .","76 . 76 . 79 - 76 . 83 - 82 - 79 - 76 .","76 . 79 . 81 . 82 - 83 - - - . . . .",
 "84 - - 83 - - 79 - 76 - - 79 - - 72 -","86 - - 84 - - 81 - 78 - - 81 - - 74 -","88 - - - 86 - 83 - 79 - - - 76 - - -","83 . 83 . 86 . 83 . 88 - - - . . . .",
 "81 - 84 - 88 - 84 - 81 - 76 - 72 - 69 -","81 . 81 . 84 - 81 . 86 - 84 - 81 - 76 -","79 - 83 - 88 - 83 - 79 - 76 - 71 - 67 -","76 . 76 . 79 - 76 . 82 - 81 - 79 - 76 .",
 "72 - 76 - 79 - 84 - 88 - 84 - 79 - 76 -","74 - 78 - 81 - 86 - 90 - 86 - 81 - 78 -","83 - - - - - 86 - 85 - 83 - 78 - - -","83 - 81 - 78 - 74 - 71 - - - . . . ."],
 "0.0800.80.0800.7",[0,1,2,3],"k.h.s.hkk.h.s.sh")
def sfx(frames):
    s=Song()
    for t,v2,n,v3 in frames: s.f.append(([None,None,t],[15,15,v2,v3],n))
    s.f.append(([None]*3,[15,15,15,15],None))
    o=s.psg(False);# drop writes to music channels
    r=bytearray();i=0
    while i<len(o):
        b=o[i]
        if b>=0x80 and (b>>5&3)<2: i+=1;continue
        r.append(b);i+=1
    return bytes(r)
S={
 'fire':sfx([(120+i*40,1+i,4,5+i) for i in range(9)]),
 'hit':sfx([(700+(i%3)*90,i//2,6,i//2) for i in range(18)]),
 'boom':sfx([(500+i*14,min(15,i//3),6 if i%4<2 else 5,min(15,i//4)) for i in range(48)]),
 'coil':sfx([(tone(n),1+i%4,None,15) for i,n in enumerate(sum([[k]*4 for k in(72,79,84,91,96)],[]))]),
 'surge':sfx([(600-i*18,3+i//6,5,4+i//4) for i in range(28)]),
 'beep':sfx([(tone(69),2,None,15)]*10),
 'go':sfx([(tone(81),1+i//6,None,15) for i in range(36)]),
 'lap':sfx([(tone(n),2+i%5//2,None,15) for i,n in enumerate(sum([[k]*5 for k in(76,81,85,88)],[]))]),
 'move':sfx([(tone(88),4,None,15)]*3),
 'pick':sfx([(tone(n),2,None,15) for n in(76,76,83,83,88,88,88)]),
}
for n,s in(('title',title),('race0',r1),('race1',r2),('race2',r3)):
    d=s.psg();open(f'gen/m_{n}.bin','wb').write(d);print(n,len(d),len(s.f)/60,'s');assert len(d)<16384
off=0;h='';blob=b''
for n,d in S.items(): h+=f'#define SFX_{n.upper()} (SFX_A+{len(blob)})\n';blob+=d
open('gen/sfx.bin','wb').write(blob);open('gen/sfx.h','w').write(h);print('sfx',len(blob))
