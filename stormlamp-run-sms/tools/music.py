# Original soundtrack for STORMLAMP RUN -> PSG streams
NOTE={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def mid(n):
    a=NOTE[n[0]];i=1
    if n[1] in '#b': a+=1 if n[1]=='#' else -1;i=2
    return a+12*(int(n[i:])+1)
def per(m): 
    p=round(3579545/(32*440*2**((m-69)/12)))
    while p>1023:p//=2
    return p
class Song:
    def __init__(s,n): s.f=[[None]*4 for _ in range(n)]  # (period/noise, vol)
    def put(s,ch,t,L,p,env,vib=0):
        for i in range(L):
            if t+i<len(s.f):
                q=p+([0,1,1,0,-1,-1][(i//2)%6] if vib and i>10 else 0)
                s.f[t+i][ch]=(q,min(15,env(i)))
    def out(s,loop=True):
        b=bytearray([1]) if loop else bytearray();lp=[-1]*4;lv=[-1]*4;wait=0
        def fl():
            nonlocal wait
            while wait: k=min(wait,8);b.append(0x37+k);wait-=k
        for fr in s.f:
            o=bytearray()
            for ch in range(4):
                p,v=fr[ch] if fr[ch] else (lp[ch],15)
                if p!=lp[ch] and p>=0 and v<15:
                    if ch<3:
                        o.append(0x80|ch<<5|p&15)
                        if lp[ch]<0 or lp[ch]>>4!=p>>4:o.append(0x40|p>>4)
                    else:o.append(0xE0|p)
                    lp[ch]=p
                if v!=lv[ch]:o.append(0x90|ch<<5|v);lv[ch]=v
            if o:
                fl();b+=o
            wait+=1
        if not loop:
            fl();b+=bytes([0x9F,0xBF,0xDF,0xFF,0x38]);wait=0
        fl();b.append(0);return bytes(b)
CH={'':(0,4,7),'m':(0,3,7),'7':(0,4,10),'s':(0,5,7),'m7':(0,3,10),'m9':(3,10,14),'M':(0,4,11),'9':(0,3,14)}
def compose(bars,sp,bassp,drum,loop=True,arpv=6,leadv=3):
    """bars: (chord, melody of 8 slots); sp frames per eighth"""
    s=Song(len(bars)*8*sp)
    for bi,(ch,mel) in enumerate(bars):
        T=bi*8*sp;r=ch[:2] if len(ch)>1 and ch[1] in '#b' else ch[0];iv=CH[ch[len(r):]];root=mid(r+'2')
        for k,c in enumerate(bassp):
            if c!='.':s.put(2,T+k*sp,sp,per(root+12+(12 if c=='o' else 7 if c=='f' else 0)),lambda i:3+i//3)
        for k in range(16):
            n=root+24+iv[k%3]+(12 if k%4==3 else 0);h=sp/2;a=int(T+k*h);z=int(T+(k+1)*h)
            s.put(1,a,z-a,per(n),lambda i:arpv+i)
        m=mel.split();k=0
        while k<8:
            if m[k] in '.-':k+=1;continue
            j=k+1
            while j<8 and m[j]=='-':j+=1
            s.put(0,T+k*sp,(j-k)*sp-1,per(mid(m[k])),lambda i:leadv+(i//9),1);k=j
        for k,c in enumerate(drum):
            if c=='k':s.put(3,T+k*sp,6,6,lambda i:2+i*2)
            if c=='s':s.put(3,T+k*sp,8,5,lambda i:3+i*2)
            if c=='h':s.put(3,T+k*sp,3,4,lambda i:7+i*3)
    return s.out(loop)
title=compose([('Am9','E5 - - - - - C5 -'),('FM','A4 - - - - - - -'),('Dm9','D5 - - - F5 - E5 -'),('E7','B4 - - - - - - -'),
 ('Am9','E5 - - - - - G5 -'),('FM','A5 - - - E5 - - -'),('Bbm7','Db5 - - - C5 - - -'),('E7','G#4 - - - B4 - - -')],19,'r.....f.','h...h...',arpv=9,leadv=4)
driveA=compose([('Dm9','. - . - . - . -'),('Dm9','A4 - - C5 - - D5 -'),('Dm9','. . F5 - E5 - C5 -'),('Bbm7','Db5 - - - - - - -'),
 ('Gm9','D5 - - Bb4 - - G4 -'),('Gm9','A4 - - - - - . .'),('A7','C#5 - - E5 - - G5 -'),('A7','F5 - E5 - C#5 - - -'),
 ('Dm9','A5 - - - G5 - F5 -'),('FM','E5 - - - C5 - - -'),('BbM','D5 - - F5 - - A5 -'),('A7','G5 - - - - - E5 -')],12,'r.rr..fr','k.h.s.hk',arpv=8,leadv=4)
driveB=compose([('Cm9','. - . - . - . -'),('Cm9','G4 - - Eb5 - - D5 -'),('AbM','C5 - - - - - G4 -'),('G7','F4 - - - B4 - - -'),
 ('Fm9','Ab4 - - C5 - - Eb5 -'),('Fm9','D5 - - - C5 - - -'),('Dbm7','E5 - - - Eb5 - Db5 -'),('G7','B4 - - - - - D5 -'),
 ('Cm9','G5 - - - F5 - Eb5 -'),('AbM','C5 - - Eb5 - - G5 -'),('Fm9','Ab5 - - - G5 - F5 -'),('G7','D5 - - - B4 - - -')],10,'rr.r.rfr','k.hks.hh',arpv=8,leadv=4)
ending=compose([('FM','A4 - - - - - C5 -'),('Em7','B4 - - - G4 - - -'),('Dm9','F4 - - A4 - - E5 -'),('Am9','C5 - - - - - - -'),
 ('FM','A4 - - - E5 - D5 -'),('G','B4 - - - D5 - - -'),('Am9','C5 - - - B4 - G4 -'),('Am9','A4 - - - - - - -')],18,'r...f...','h...h...',arpv=9,leadv=4)
clear=compose([('Dm9','A4 - C5 - E5 - - -'),('Am9','D5 - - C5 - - - -')],9,'r...f...','h...h...',False,arpv=8,leadv=4)
over=compose([('Dm9','F4 - - E4 - - D4 -'),('Bbm7','Db4 - - - - - - -')],18,'r.......','........',False,arpv=9,leadv=4)
quiet=compose([('FM','A4 - - - C5 - - -'),('Em7','B4 - - - - - G4 -'),('Dm9','A4 - - - F4 - - -'),('Am9','E4 - - - - - - -'),
 ('FM','C5 - - - A4 - E5 -'),('Em7','D5 - - - B4 - - -'),('Bbm7','Db5 - - - - - - -'),('E7','B4 - - - G#4 - - -')],22,'r.......','........',arpv=10,leadv=5)
drivec=compose([('Gm9','. - . - . - . -'),('Gm9','. . D5 - . . C5 -'),('Ebm7','Bb4 - - - - - Db5 -'),('D7','C5 - - - A4 - - -'),
 ('Gm9','G4 - - Bb4 - - D5 -'),('Cm9','Eb5 - - - D5 - C5 -'),('Ebm7','Db5 - - Bb4 - - Gb4 -'),('D7','A4 - - - F#4 - - -')],11,'r..r..r.','k..hs..h',arpv=9,leadv=4)
boss=compose([('Am9','A4 - . A4 . A4 C5 -'),('Am9','B4 - - - - - . .'),('FM','C5 - . C5 . C5 E5 -'),('E7','D5 - - - G#4 - - -'),
 ('Am9','E5 - - C5 - - A4 -'),('Bbm7','F5 - - Db5 - - Bb4 -'),('FM','E5 - C5 - A4 - E5 -'),('E7','G#5 - - - E5 - B4 -'),
 ('Dm9','A5 - - - F5 - - -'),('Bbm7','Ab5 - - - F5 - Db5 -'),('E7','G#5 - B5 - G#5 - E5 -'),('E7','D5 - B4 - G#4 - E4 -')],9,'rrrorrfo','kskhkskk',arpv=8,leadv=3)
songs=dict(title=title,drivea=driveA,driveb=driveB,ending=ending,clear=clear,over=over,quiet=quiet,drivec=drivec,boss=boss)
def sfx(fr):  # list of (tone|None, vol, noise|None, nvol)
    b=bytearray()
    for t,v,n,nv in fr:
        if t is not None:p=per(t);b+=bytes([0xC0|p&15,0x40|p>>4])
        b.append(0xD0|v)
        if n is not None:b.append(0xE0|n)
        b.append(0xF0|nv);b.append(0x38)
    b+=bytes([0xDF,0xFF,0x38,0]);return bytes(b)
S=dict(
 prompt=sfx([(88,1,None,15)]*4+[(95,1,None,15)]*5+[(88,3,None,15)]*4+[(95,2+i,None,15) for i in range(9)]),
 ok=sfx([(84,2,None,15)]*3+[(88,2,None,15)]*3+[(91,2,None,15)]*3+[(96,2+i,None,15) for i in range(12)]),
 bad=sfx([(45+(i//2%2),2,None,15) for i in range(16)]),
 crash=sfx([(60-i,3+i//4,4 if i<6 else 5 if i<16 else 6,i//4) for i in range(44)]),
 boost=sfx([(50+i,5,5,2+i//4) for i in range(40)]),
 lamp=sfx([(100-i%3*5,2+i//3,None,15) for i in range(30)]),
 tick=sfx([(70,7,None,15)]*2+[(70,11,None,15)]*2),
 claw=sfx([(33+(i%3),4+i//8,5 if i%4<2 else 6,4+i//6) for i in range(40)]),
 blip=sfx([(80,5,None,15)]*2),
 thunder=sfx([(None,15,6 if i%5 else 5,2+i//5) for i in range(55)]))
B=16384;blob=bytearray();h=open('gen/music.h','w')
for k,d in songs.items():
    assert len(d)<B
    if len(blob)//B!=(len(blob)+len(d)-1)//B:blob+=bytes(-len(blob)%B)
    h.write(f'#define SONG_{k.upper()} {len(blob)//B},(void*)0x{0x8000+len(blob)%B:x}\n');print(k,len(d));blob+=d
blob+=bytes(-len(blob)%B);open('gen/music.bin','wb').write(blob)
c=open('gen/sfx.c','w')
for k,d in S.items():c.write(f'const unsigned char sfx_{k}[]={{'+','.join(map(str,d))+'};\n');h.write(f'extern const unsigned char sfx_{k}[];\n')
print('banks',len(blob)//B)
