"""Original tunes -> PSG streams (PSGlib format)."""
import math
N={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
def per(m):
    f=440*2**((m-69)/12);return max(1,min(1023,round(3579545/32/f)))
def squash(d):
    """PSGlib phrase compression: 0x08+(n-4), offset16 repeats n (4..51) earlier literal bytes"""
    out=bytearray();lit=bytearray();idx={};i=0          # lit marks output bytes that may be copied from
    def add(b,ok):
        out.append(b);lit.append(ok);k=len(out)-4
        if k>=0 and all(lit[k:]):idx.setdefault(bytes(out[k:]),[]).append(k)
    while i<len(d):
        best=0;at=0
        if d[i]>1:
            for k in idx.get(bytes(d[i:i+4]),())[-400:]:
                n=4
                while n<51 and k+n<len(out) and i+n<len(d) and lit[k+n] and out[k+n]==d[i+n] and d[i+n]>1:n+=1
                if n>best:best=n;at=k
                if n==51:break
        if best>=5:
            for b in(8+best-4,at&255,at>>8):add(b,0)
            i+=best
        else:add(d[i],d[i]>1);i+=1
    assert expand(out)==bytes(d);return bytes(out)
def expand(c):
    o=bytearray();i=0
    while i<len(c):
        b=c[i]
        if 8<=b<=0x37:k=c[i+1]|c[i+2]<<8;o+=c[k:k+b-4];i+=3
        else:o.append(b);i+=1
    return bytes(o)
def note(s):
    if s in'-.':return None
    m=N[s[0]];i=1
    if s[1]=='#':m+=1;i=2
    return m+12*(int(s[i])+1)
class P:
    def __init__(s):s.o=bytearray();s.t=[None]*4;s.v=[None]*4;s.w=0
    def tone(s,c,p):
        if s.t[c]!=p:
            s.fl();s.t[c]=p
            if c<3:s.o+=bytes([0x80|c<<5|p&15,0x40|p>>4])
            else:s.o.append(0xE0|p)
    def vol(s,c,v):
        if s.v[c]!=v:s.fl();s.v[c]=v;s.o.append(0x90|c<<5|v)
    def end(s):s.w+=1
    def fl(s):
        while s.w:k=min(8,s.w);s.o.append(0x38+k-1);s.w-=k
    def done(s):s.fl();s.o.append(0);return bytes(s.o)
def song(secs,spt,lead=None):
    """secs: list of (melody, chords, bass, arp, drums, options); lead sections play once, before the loop point"""
    p=P();lead=lead or []
    def play(sec):
        mel,ch,bpat,arp,drum,opt=sec;ma=99;mm=None;mel=mel.split();oc=opt.get('oct',0);soft=opt.get('soft',0)
        for st in range(len(ch)*16):
            root,q=ch[st//16];tri=(0,3,7,12) if q=='m' else(0,4,7,12) if q=='M' else(0,5,7,12)
            if st%2==0 and mel:
                t=mel[(st//2)%len(mel)]
                if t=='.':mm=None
                elif t!='-':mm=note(t)+oc;ma=0
            b=bpat[st%16];a=arp[st%16];d=drum[st%16]
            if opt.get('fill') and st>=len(ch)*16-8:d='s.sskkss'[st%8]
            for k in range(spt):
                if mm is None:
                    if not opt.get('echo'):p.vol(0,15)
                else:
                    m=per(mm);m+=(0,0,1,0,-1,0)[ma%6] if ma>14 and m>60 else 0
                    p.tone(0,m);p.vol(0,min(9+soft,2+soft+ma//7))
                ma+=1
                if a>=0:p.tone(1,per(root+24+opt.get('ao',0)+tri[a]));p.vol(1,min(15,6+soft+k))
                else:p.vol(1,min(15,8+k) if p.t[1] is not None else 15)
                if b>=0:p.tone(2,per(root+b));p.vol(2,min(15,2+k//2))
                if d=='k':
                    if k==0:p.tone(3,6);p.vol(3,3)
                    else:p.vol(3,min(15,4+k*4))
                elif d=='s':
                    if k==0:p.tone(3,5)
                    p.vol(3,min(15,3+k*2))
                elif d=='h':
                    if k==0:p.tone(3,4)
                    p.vol(3,min(15,8+k*3))
                else:p.vol(3,15)
                p.end()
    for x in lead:play(x)
    p.fl();p.o.append(1);p.t=[None]*4;p.v=[None]*4      # loop point: every register is written afresh
    for x in secs:play(x)
    return p.done()
def tune(mel,ch,spt,b,a,d,mel2,ch2,short=False):
    """intro, verse, verse with counter-arpeggio, bridge, breakdown, verse up high, bridge again"""
    a2=a[::-1];a3=[x if i%2==0 else -1 for i,x in enumerate(a)];b2=[x if i%4==0 else -1 for i,x in enumerate(b)]
    d2='h...h...h...h...';n=len(ch);h=max(2,n//2)
    half=' '.join(mel.split()[:h*8])
    S=[(mel,ch,b,a,d,{}),(mel,ch,b,a2,d,{'fill':1}),(mel2,ch2,b,a,d,{'fill':1}),
       (half,ch[:h],b2,a3,d2,{'oct':-12 if min(note(t) for t in half.split() if t not in '-.')>=57 else 0,'soft':3}),
       (mel,ch,b,a,d,{'ao':12,'fill':1}),(mel2,ch2,b,a2,d,{'ao':0,'fill':1})]
    return song(S,spt,[('',ch[:2],b,a3,d2,{})])
o=lambda s:[int(x) if x!='.' else -1 for x in s.split()]
def songs():
    A=tune("""e5 - - g5 f#5 - d5 -  b4 - - - . b4 d5 e5  c5 - - e5 d5 - b4 -  a4 - - - . . . .
              e5 - - g5 a5 - b5 -  g5 - - - . f#5 g5 a5  b5 - a5 g5 a5 - f#5 -  g5 - - - f#5 - d5 -""",
      [(45-5,'m'),(47,'m'),(48,'M'),(45,'m'),(40,'m'),(43,'M'),(48,'M'),(50,'M')],7,o('12 . 12 24 . 12 . 12 12 . 12 24 . 12 24 .'),o('0 1 2 3 2 1 0 1 2 3 2 1 0 1 2 3'),'k.h.s.hhk.k.s.hs',
      'c5 - e5 - g5 - e5 -  d5 - f#5 - a5 - f#5 -  g5 - - f#5 e5 - b4 -  e5 - - - - - . .  e5 - g5 - c6 - b5 -  a5 - - f#5 - - d5 -  d#5 - f#5 - b5 - a5 -  f#5 - d#5 - b4 - - -',
      [(48,'M'),(50,'M'),(40,'m'),(40,'m'),(48,'M'),(50,'M'),(47,'M'),(47,'M')])
    B=tune("""a4 a4 - c5 - d5 - -  e5 - - d5 - c5 - -  a4 a4 - c5 - d5 - f5  e5 - - - . . . .
              f5 - - e5 - d5 - -  g5 - - f5 - e5 - -  a5 - g5 - f5 - d5 -  e5 - g#5 - b5 - - -""",
      [(45,'m'),(45,'m'),(41,'M'),(43,'M'),(41,'M'),(43,'M'),(38,'m'),(40,'M')],6,o('12 12 . 12 12 24 . 12 12 12 . 12 24 . 22 24'),o('0 2 1 3 0 2 1 3 0 2 1 3 0 2 1 3'),'k.hks.hhk.hks.ss',
      'd5 - f5 - a5 - f5 d5  c5 - e5 - a5 - - -  d5 d5 - f5 - a5 - f5  e5 - - c5 - - a4 -  c5 - f5 - a5 - f5 -  d5 - g5 - b5 - g5 -  g#5 - - e5 - - b4 -  e5 - - - . . . .',
      [(38,'m'),(45,'m'),(38,'m'),(45,'m'),(41,'M'),(43,'M'),(40,'M'),(40,'M')])
    C=tune("""c5 - - - c#5 - - -  g4 - - - f#4 - g4 -  c5 - - - d#5 - - -  d5 - c#5 - c5 - g4 -""",
      [(36+12,'m'),(37+12,'M'),(36+12,'m'),(43,'s')],6,o('0 0 12 0 0 12 0 1 0 0 12 0 0 12 13 12'),o('0 . 1 . 2 . 1 . 3 . 2 . 1 . 0 .'),'k.k.s.k.k.k.s.ss',
      'c5 - d#5 - g#5 - - -  g5 - - d5 - - b4 -  f5 - g#5 - f5 - c5 -  b4 - d5 - g4 - - -',
      [(44,'M'),(43,'M'),(41,'m'),(43,'M')])
    D=tune("""e4 - g4 - b4 - e5 -  d5 - - - b4 - - -  c5 - b4 - g4 - e4 -  f#4 - - - . . . .""",
      [(40,'m'),(43,'M'),(48,'M'),(47,'m')],9,o('12 . . . 19 . . . 12 . . . 19 . 24 .'),o('0 1 2 3 2 1 0 1 2 3 2 1 0 1 2 1'),'................',
      'e5 - - - g5 - - -  d5 - - - b4 - - -  c5 - e5 - a4 - - -  b4 - - - - - . .',
      [(48,'M'),(43,'M'),(45,'m'),(47,'m')])
    # title: broad and heroic
    T=tune("""a4 - e5 - d5 c5 b4 -  c5 - - - g4 - - -  f4 - a4 - c5 - f5 -  e5 - - - b4 - - -
              a4 - e5 - d5 c5 b4 -  g5 - f5 - e5 - d5 -  c5 - d5 - e5 - a5 -  g#5 - - - e5 - - -""",
      [(45,'m'),(48,'M'),(41,'M'),(43,'M'),(45,'m'),(43,'M'),(41,'M'),(40,'M')],8,o('12 . . 12 . . 12 . 12 . . 12 . . 24 .'),o('0 1 2 3 1 2 3 2 0 1 2 3 1 2 3 2'),'k...s..kk...s.h.',
      'f5 - - c5 - - a4 -  g5 - - d5 - - b4 -  e5 - g5 - c6 - g5 -  a5 - - - e5 - - -  f5 - a5 - c6 - a5 -  b5 - - g5 - - d5 -  e5 - g#5 - b5 - g#5 -  e5 - - - - - . .',
      [(41,'M'),(43,'M'),(48,'M'),(45,'m'),(41,'M'),(43,'M'),(40,'M'),(40,'M')])
    # furnace canyon: driving, phrygian colour
    M2=tune("""e4 - f4 - g#4 - a4 -  b4 - - a4 g#4 - e4 -  f4 - a4 - c5 - b4 -  a4 - g#4 - f4 - - -
               e5 - d5 - c5 - b4 -  a4 - - b4 c5 - a4 -  f4 - g#4 - b4 - d5 -  e5 - - - . . . .""",
      [(40,'M'),(40,'M'),(41,'M'),(41,'M'),(45,'m'),(41,'M'),(40,'M'),(40,'M')],7,o('12 12 . 12 . 12 13 . 12 12 . 12 . 16 13 .'),o('0 . 2 . 1 . 3 . 0 . 2 . 3 . 1 .'),'k.hsk.h.k.hsk.sh',
      'a4 c5 - e5 - c5 a4 -  e5 - d5 - c5 - - -  f5 - e5 - c5 - a4 -  c5 - - - a4 - - -  d5 - f5 - a5 - f5 -  e5 - d5 - a4 - - -  g#4 - b4 - e5 - d5 -  b4 - g#4 - e4 - - -',
      [(45,'m'),(45,'m'),(41,'M'),(41,'M'),(38,'m'),(38,'m'),(40,'M'),(40,'M')])
    # storm crown: cold, syncopated neon
    M3=tune("""d5 - - a4 - - c5 -  a#4 - - f4 - - a4 -  g4 - - a#4 - - d5 -  c#5 - - - a4 - - -
               f5 - - d5 - - e5 -  d5 - - a#4 - - c5 -  a#4 - a4 - g4 - a#4 -  a4 - - - . . . .""",
      [(38,'m'),(46,'M'),(43,'m'),(45,'M'),(38,'m'),(46,'M'),(43,'m'),(45,'M')],7,o('12 . 12 12 . 12 . 12 12 . 12 12 . 12 24 .'),o('0 2 3 2 1 2 3 2 0 2 3 2 1 2 3 1'),'k.hhs.hkk.hhs.hs',
      'a#4 - d5 - g5 - - -  e5 - - c5 - - g4 -  a4 - c5 - f5 - - -  d5 - - a#4 - - f4 -  g4 a#4 d5 - g5 - f5 -  d5 - - - a#4 - - -  c#5 - e5 - a5 - g5 -  e5 - - - c#5 - - -',
      [(43,'m'),(48,'M'),(41,'M'),(46,'M'),(43,'m'),(43,'m'),(45,'M'),(45,'M')])
    # white deluge: high and open, major with a sting
    M4=tune("""g5 - - f#5 - - d5 -  e5 - - - b4 - - -  c5 - - d5 - - e5 -  d5 - - - - - . .
               b4 - - d5 - - g5 -  f#5 - - - e5 - d5 -  e5 - - c5 - - a4 -  b4 - - - d5 - - -""",
      [(43,'M'),(40,'m'),(48,'M'),(38,'M'),(43,'M'),(47,'m'),(45,'m'),(38,'M')],7,o('12 . 12 . 19 . 12 . 24 . 12 . 19 . 12 .'),o('3 2 1 0 1 2 3 2 3 2 1 0 1 2 3 2'),'k.h.s.hhk.k.s.h.',
      'e5 - g5 - b5 - g5 -  c5 - e5 - g5 - e5 -  d5 - g5 - b5 - - -  a5 - - f#5 - - d5 -  g5 - - e5 - - b4 -  e5 - - g5 - - c5 -  b4 - d5 - g5 - - -  f#5 - - - a5 - - -',
      [(40,'m'),(48,'M'),(43,'M'),(38,'M'),(40,'m'),(48,'M'),(43,'M'),(38,'M')])
    # second chase
    E=tune("""d4 d4 - f4 - g4 - -  a4 - - g4 - f4 - -  d4 d4 - f4 - a4 - c5  a#4 - a4 - g4 - - -
              d5 - c5 - a4 - c5 -  d5 - - f5 - - e5 -  d5 - a#4 - g4 - a#4 -  a4 - c#5 - e5 - - -""",
      [(38,'m'),(38,'m'),(46,'M'),(43,'m'),(38,'m'),(46,'M'),(43,'m'),(45,'M')],5,o('12 12 24 12 12 12 24 . 12 12 24 12 12 24 22 24'),o('0 3 1 3 2 3 1 3 0 3 1 3 2 3 1 3'),'k.hkshh.k.hksh.s',
      'f5 - d5 - a#4 - d5 -  g5 - e5 - c5 - e5 -  f5 - a5 - f5 - d5 -  a4 - - - d5 - - -  a#5 - - f5 - - d5 -  c6 - - g5 - - e5 -  c#5 - e5 - a5 - e5 -  a5 - - - . . . .',
      [(46,'M'),(48,'M'),(38,'m'),(38,'m'),(46,'M'),(48,'M'),(45,'M'),(45,'M')])
    # opening scene: a slow build that breaks into the drums for the launch
    e=[-1]*16;pad=o('0 . . . 2 . . . 1 . . . 2 . . .');run=o('0 1 2 3 1 2 3 2 0 1 2 3 1 2 3 2');lo=o('12 . . . . . . . 12 . . . . . . .')
    I=song([("e4 - - - - - - -  g4 - - - f#4 - - -",[(40,'m'),(40,'m')],lo,e,'.'*16,{'soft':3}),
            ("g4 - - - c5 - - -  b4 - - - - - - -",[(48,'M'),(40,'m')],lo,pad,'k...............',{'soft':1}),
            ("c5 - - - e5 - - -  d#5 - - - f#5 - - -",[(45,'m'),(47,'M')],o('12 . . 12 . . 12 . 12 . . 12 . . 12 .'),pad,'k.......k.......',{}),
            ("e5 - g5 - b5 - - -  a5 - f#5 - d5 - - -  e5 - g5 - b5 - d6 -  b5 - - - - - - -",[(40,'m'),(50,'M'),(48,'M'),(40,'m')],o('12 . 12 12 . 12 . 12 12 . 12 12 . 12 24 .'),run,'k.h.s.h.k.k.s.hh',{'fill':1})],9)
    return [squash(x) for x in(T,A,M2,M3,M4,B,E,C,D,I)]
def sfx():
    out=[]
    def mk(seq):
        o=bytearray()
        for f in seq:
            for x in f:
                if x[0]=='t':o+=bytes([0xC0|x[1]&15,0x40|x[1]>>4])
                elif x[0]=='v':o.append(0xD0|x[1])
                elif x[0]=='n':o.append(0xE0|x[1])
                elif x[0]=='w':o.append(0xF0|x[1])
            o.append(0x38)
        o.append(0);return bytes(o)
    out.append(mk([[('n',4),('w',5)],[('w',9)],[('w',13)],[('w',15)]]))                                        # gun
    out.append(mk([[('n',5),('w',0)]]+[[('w',k//2)] for k in range(1,31)]))                                    # small boom
    out.append(mk([[('t',60+k*14),('v',2+k//3),('n',5),('w',4+k//3)] for k in range(32)]+[[('v',15),('w',15)]]))   # missile
    out.append(mk([[('t',(700,300)[k&1]),('v',k//2),('n',6),('w',k//2)] for k in range(24)]+[[('v',15),('w',15)]]))  # hit
    out.append(mk([[('t',(200,160,133,100)[k//4]),('v',2)] for k in range(16)]+[[('v',15)]]))                  # pickup
    out.append(mk([[('t',min(1000,300+k*9)),('v',k//6),('n',6 if k%6<3 else 5),('w',k//6)] for k in range(90)]+[[('v',15),('w',15)]])) # big boom
    out.append(mk([[('t',(110,150)[k//3&1]),('v',5)] for k in range(9)]+[[('v',15)]]))                          # warning
    out.append(mk([[('t',max(20,300-k*22)),('v',3+k//3)] for k in range(12)]+[[('v',15)]]))                    # gear
    return out
if __name__=='__main__':
    print([len(x) for x in songs()],[len(x) for x in sfx()])
