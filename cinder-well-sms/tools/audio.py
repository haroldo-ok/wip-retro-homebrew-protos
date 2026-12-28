"""Compose music + sound effects straight to PSGlib streams -> build/audio.bin (one 16K bank) + src/audio_data.h"""
import math,random
CLK=3579545/32
NOTE={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
def per(m):return max(1,min(1023,round(CLK/(440*2**((m-69)/12)))))
def parse(s):
    """'a3:4 r:2 c#4:8' -> [(midi|None,steps)]"""
    o=[]
    for t in s.split():
        n,l=(t.split(':')+['1'])[:2]
        if n=='r':o.append((None,int(l)))
        elif n=='-':o[-1]=(o[-1][0],o[-1][1]+int(l))
        else:
            m=NOTE[n[0]]+12*(int(n[-1])+1)+(n[1:-1].count('#'))-(n[1:-1].count('b'));o.append((m,int(l)))
    return o
class PSG:
    def __init__(s):s.frames=[]
    def render(s,frames,loop):
        """frames: list of dict(ch->(period,vol)); ch3 -> (noisectl,vol)"""
        o=bytearray()
        if loop:o.append(1)
        st={};wait=0
        def flush(w):
            while w>0:k=min(w,8);o.append(0x38+k-1);w-=k
        first=True;pend=0
        for f in frames:
            w=bytearray()
            for ch,(p,v) in sorted(f.items()):
                if ch<3:
                    q=st.get((ch,'p'))
                    if v<15 and p!=q:
                        w.append(0x80|ch<<5|(p&15))
                        if q is None or (p>>4)!=(q>>4):w.append(0x40|p>>4)
                        st[ch,'p']=p
                elif v<15 and (st.get((3,'p'))!=p or f.get('hit')):w.append(0xE0|p);st[3,'p']=p
                if st.get((ch,'v'))!=v:w.append(0x90|ch<<5|v);st[ch,'v']=v
            if w:flush(pend);pend=0;o+=w
            pend+=1
        flush(pend);o.append(0);return bytes(o)
ENV={'pluck':lambda t,l:min(15,2+t//3),'soft':lambda t,l:min(13,(4-t if t<3 else 2)+max(0,(t-6)//7)),'bass':lambda t,l:min(15,1+t//5),
     'stab':lambda t,l:min(15,3+t//2),'pad':lambda t,l:min(12,max(5,9-t//4) if t<l*.6 else 6+int((t-l*.6)//5)),'bell':lambda t,l:min(15,1+t//6)}
def song(step,voices,drums='',loop=True,vib=()):
    tot=max(sum(l for _,l in parse(v[0])) for v in voices)*step
    F=[{0:(1,15),1:(1,15),2:(1,15),3:(4,15)} for _ in range(tot)]
    for ch,(s,e,att) in enumerate(voices):
        ev=parse(s);t=0;n=0;L=sum(l for _,l in ev)*step
        while t<tot:
            m,l=ev[n%len(ev)];n+=1
            for k in range(l*step):
                if t+k<tot:
                    if m is None:F[t+k][ch]=(1,15)
                    else:
                        p=per(m)
                        if ch in vib and k>14:p+=round(1.2*p/200*math.sin(k*.7))
                        F[t+k][ch]=(p,min(15,ENV[e](k,l*step)+att))
            t+=l*step
    if drums:
        d=drums.replace(' ','')
        for i in range(tot//step):
            c=d[i%len(d)];nx={'k':(6,(1,3,6,9,12)),'s':(5,(2,4,6,8,10,12)),'h':(4,(7,11)),'.':None}[c]
            if nx:
                for k,v in enumerate(nx[1]):
                    if i*step+k<tot:F[i*step+k][3]=(nx[0],v)
    return PSG().render(F,loop)
M={}
M['title']=song(9,[
 ('d4:4 f4:4 a4:6 g4:2 f4:4 e4:4 d4:8 bb3:4 d4:4 f4:6 e4:2 d4:4 c4:4 a3:8 '
  'd4:4 f4:4 a4:6 c5:2 d5:4 c5:4 a4:8 bb4:4 a4:4 g4:4 f4:4 e4:4 c#4:4 d4:8','soft',0),
 ('d3 a3 d4 a3 '*4+'g3 bb3 d4 bb3 '*2+'d3 a3 d4 a3 '*2+'bb2 f3 bb3 f3 '*4+'f3 a3 c4 a3 '*2+'a2 e3 a3 e3 '*2+
  'd3 a3 d4 a3 '*4+'bb2 f3 bb3 f3 '*2+'f3 a3 c4 a3 '*2+'g3 bb3 d4 bb3 '*2+'d3 a3 d4 a3 '*2+'a2 e3 c#4 e3 '*2+'d3 a3 d4 a3 '*2,'pluck',5),
 ('d3:16 g3:8 d3:8 bb2:16 f3:8 a2:8 d3:16 bb2:8 f3:8 g3:8 d3:8 a2:8 d3:8','bass',4)],vib=(0,))
M['rim']=song(10,[
 ('f4:3 g4:1 a4:4 c5:4 a4:4 bb4:3 a4:1 g4:4 e4:8 f4:3 g4:1 a4:4 d5:4 c5:4 bb4:2 a4:2 g4:4 f4:8','soft',1),
 ('f3 c4 a3 c4 '*4+'g3 d4 bb3 d4 '*2+'c3 g3 e3 g3 '*2+'f3 c4 a3 c4 '*2+'bb2 f3 d3 f3 '*2+'c3 g3 bb3 g3 '*2+'f3 c4 a3 c4 '*2,'pluck',5),
 ('f3:16 g3:8 c3:8 f3:8 bb2:8 c3:8 f3:8','bass',5)],vib=(0,))
M['crypt']=song(12,[
 ('r:4 a4:3 bb4:1 a4:8 r:4 g4:3 f4:1 e4:8 r:4 a4:3 c5:1 bb4:6 a4:2 g#4:4 a4:12','bell',3),
 ('a3 r e4 r a3 r f4 r a3 r e4 r a3 r bb3 r g3 r d4 r g3 r bb3 r e3 r b3 r e3 r f3 r','stab',6),
 ('a2:16 g3:8 e3:8 a2:8 bb2:8 e3:4 a2:12','bass',4)],'k.......h.......k...h.......s...')
M['battle']=song(6,[
 ('e4:2 g4:2 b4:4 a4:2 g4:2 f#4:4 e4:2 g4:2 b4:2 d5:2 c5:4 b4:4 e5:2 d5:2 b4:4 c5:2 b4:2 a4:4 g4:2 a4:2 b4:2 f#4:2 e4:8 '
  'g4:2 a4:2 b4:4 d5:2 b4:2 g4:4 a4:2 b4:2 c5:4 b4:2 a4:2 f#4:4 g4:2 f#4:2 e4:4 c4:2 d4:2 e4:4 f#4:2 g4:2 a4:2 b4:2 d#4:8','stab',0),
 ('e4 r b3 r g3 b3 r e4 '*2+'c4 r g3 r e3 g3 r c4 '*1+'d4 r a3 r f#3 a3 r d4 ','stab',5),
 (('e3 e3 e4 e3 '*4+'c3 c3 c4 c3 '*2+'d3 d3 d4 d3 '*2)*1,'bass',2)],'k.h.s.h.k.hks.hh')
M['boss']=song(5,[
 ('d4:2 eb4:2 d4:2 a4:2 ab4:4 f4:4 d4:2 eb4:2 d4:2 bb4:2 a4:8 d5:2 c5:2 bb4:2 a4:2 ab4:4 b4:4 a4:2 f4:2 eb4:2 c#4:2 d4:8 '
  'f4:2 g4:2 ab4:4 g4:2 f4:2 eb4:4 f4:2 g4:2 ab4:2 b4:2 c5:8 d5:4 eb5:4 d5:2 c5:2 b4:2 ab4:2 a4:4 c#5:4 d5:8','stab',0),
 ('d4 d4 r f4 r d4 ab3 r '*2+'c4 c4 r eb4 r c4 g3 r '+'a3 a3 r c#4 r e4 a3 r ','stab',4),
 ('d3 d3 a2 d3 f3 d3 ab3 a3 '*2+'c3 c3 g3 c3 eb3 c3 f#3 g3 '+'a2 a2 e3 a2 c#3 a2 bb2 a2 ','bass',1)],'k.hks.h.kkh.s.hs')
M['cistern']=song(11,[
 ('r:4 d5:2 r:2 c5:3 r:5 g4:2 a4:2 c5:8 r:4 d5:2 r:2 f5:3 e5:1 d5:4 c5:8 r:4 a4:3 g4:1 f4:8 g4:4 a4:2 c5:2 d5:12 r:4','bell',2),
 ('d4 a3 r f4 r a3 e4 r d4 a3 r f4 r c4 e4 r c4 g3 r e4 r g3 d4 r bb3 f3 r d4 r f3 c4 r '*1,'pluck',5),
 ('d3:16 c3:8 bb2:8 g3:8 a2:8 d3:16','pad',3)],'................h.......h...h...',vib=(0,))
M['furnace']=song(9,[
 ('e4:3 f4:1 e4:4 b3:4 c4:4 b3:8 r:4 e4:3 f4:1 g4:4 f4:2 e4:2 d#4:4 e4:12 g4:3 a4:1 b4:4 a4:2 g4:2 f4:4 e4:8 d#4:4 f#4:4 b3:8','stab',1),
 ('e3 r b3 e3 r f3 c4 r e3 r b3 e3 r d#3 a3 r ','stab',5),
 ('e3:3 e3:1 e3:4 f3:3 f3:1 e3:4 e3:3 e3:1 e3:4 c3:4 b2:4','bass',2)],'k..kh...k..ks...k..kh..hk.kks...')
M['underwell']=song(14,[
 ('r:4 g5:2 f#5:2 d5:8 r:4 bb4:2 a4:2 f#4:8 r:4 g4:2 bb4:2 eb5:4 d5:4 r:4 c5:2 bb4:2 a4:8','bell',2),
 ('g4 r d5 r bb4 r d5 r g4 r eb5 r c5 r eb5 r f#4 r d5 r a4 r d5 r g4 r d5 r bb4 r a4 r ','bell',7),
 ('g3:8 eb3:8 d3:8 g3:4 f#3:4','pad',3)],vib=(0,))
M['winter']=song(5,[
 ('g4:4 bb4:2 a4:2 g4:4 d5:4 eb5:6 d5:2 c5:4 bb4:4 a4:4 c5:2 bb4:2 a4:4 f#4:4 g4:12 r:4 '
  'g5:4 f5:2 eb5:2 d5:4 bb4:4 c5:6 d5:2 eb5:4 c5:4 d5:4 c5:2 bb4:2 a4:4 f#4:2 a4:2 g4:12 r:4','stab',0),
 ('g4 d4 bb3 d4 g4 d4 bb3 d4 eb4 c4 g3 c4 eb4 c4 g3 c4 f#4 d4 a3 d4 f#4 d4 a3 d4 g4 d4 bb3 d4 a4 f#4 d4 a3 ','pluck',4),
 ('g3 g3 d3 g3 g3 g3 bb3 g3 c3 c3 g3 c3 c3 c3 eb3 c3 d3 d3 a3 d3 d3 d3 f#3 d3 g3 g3 d3 g3 d3 d3 f#3 a3 ','bass',1)],'k.hhs.hkk.hhs.hs',vib=())
M['dawn']=song(11,[('f4:3 g4:1 a4:4 c5:4 d5:3 c5:1 a4:8 g4:3 a4:1 bb4:4 d5:4 c5:12 f5:3 e5:1 d5:4 c5:4 a4:3 bb4:1 c5:8 d5:3 c5:1 bb4:4 g4:4 f4:12','soft',0),
 ('f3 c4 a3 c4 '*2+'d4 a3 f3 a3 '*2+'g3 d4 bb3 d4 '*2+'c4 g3 e3 g3 '*2+'f3 c4 a3 c4 '*2+'a3 f3 c4 f3 '*2+'bb3 f3 d4 f3 '*2+'f3 c4 a3 c4 '*2,'pluck',4),
 ('f3:8 d3:8 g3:8 c3:8 f3:8 a2:8 bb2:4 c3:4 f3:8','bass',3)],vib=(0,))
M['victory']=song(9,[('d4:2 f#4:2 a4:4 d5:6 c#5:2 b4:4 a4:4 g4:2 a4:2 b4:4 a4:8 d5:4 e5:4 f#5:6 e5:2 d5:4 b4:4 a4:4 c#5:4 d5:16','soft',0),
 ('d4 a3 f#3 a3 '*4+'g3 b3 d4 b3 '*2+'d4 a3 f#3 a3 '*2+'b3 f#3 d3 f#3 '*2+'g3 b3 d4 b3 '*2+'a3 e3 c#3 e3 '*1+'d4 a3 f#3 a3 '*5,'pluck',4),
 ('d3:16 g3:8 d3:8 b2:8 g3:8 a2:4 d3:20','bass',2)],vib=(0,))
M['dirge']=song(12,[('a4:4 g4:2 f4:2 e4:6 d4:2 f4:4 e4:4 d4:2 c#4:2 d4:12','soft',0),('f4:8 c#4:8 d4:8 a3:4 a3:12','soft',4),('d3:8 a2:8 bb2:4 a2:4 d3:16','bass',2)],loop=False,vib=(0,))
# --------------------------------------------------------------- effects on channels 2+3
R=random.Random(4);X={}
def sfx(n,f):X[n]=PSG().render(f,False)
def fr(n,tone=None,noise=None):
    o=[]
    for i in range(n):
        d={}
        t=tone(i) if tone else None;d[2]=(max(1,min(1023,int(t[0]))),max(0,min(15,int(t[1])))) if t else (1,15)
        z=noise(i) if noise else None;d[3]=(z[0],max(0,min(15,int(z[1])))) if z else (4,15)
        o.append(d)
    o.append({2:(1,15),3:(4,15)});return o
sfx('swing',fr(9,None,lambda i:(4,abs(i-4)*2.2+2)))
sfx('hit',fr(14,lambda i:(180+i*45,i),lambda i:(5 if i<4 else 6,i)))
sfx('hurt',fr(22,lambda i:(420+i*22+(i%2)*60,i*.6),lambda i:(6,i*.8)))
sfx('whoosh',fr(24,lambda i:(900-i*28,12-i*.3),lambda i:(5,11-i*.4)))
sfx('boom',fr(34,lambda i:(500+i*15+(i%3)*40,i*.45),lambda i:(6 if i%3 else 5,i*.42)))
sfx('clang',fr(26,lambda i:((58,71,49)[i%3],i*.55),lambda i:(4,i*3)))
sfx('growl',fr(30,lambda i:(850+90*math.sin(i*1.9)+i*4,3+abs(i-9)*.4),lambda i:(6,8+abs(i-9)*.4)))
sfx('die',fr(48,lambda i:(200+i*16+(i%4)*30,i*.3),lambda i:(5 if i%5 else 6,2+i*.27)))
sfx('coin',fr(24,lambda i:(113 if i<5 else 85,(i if i<5 else (i-5)*.7))))
sfx('magic',fr(42,lambda i:(per([62,66,69,74,78,81,86][(i//3)%7]),2+i*.3)))
sfx('step',fr(5,None,lambda i:(5,6+i*2)))
sfx('creak',fr(28,lambda i:(700-i*9+(i%2)*25,6 if (i//2)%3 else 10),None))
sfx('drink',fr(36,lambda i:(420-((i%9)*26),4 if i%9<6 else 15)))
sfx('cursor',fr(4,lambda i:(170,5+i*3)))
sfx('ok',fr(10,lambda i:(160 if i<4 else 107,4+i)))
sfx('heal',fr(36,lambda i:(per([60,64,67,72,76,79][min(5,i//4)]),2+i*.32)))
sfx('fall',fr(26,lambda i:(120+i*14,3+i*.3)))
sfx('flame',fr(36,None,lambda i:(5 if (i*7)%5 else 4,3+abs(i-10)*.35)))
# voices
S_=math.sin
sfx('cry_murk',fr(30,lambda i:(560+170*S_(i*.9)+i*6,3+i*.3),lambda i:(6,9+(i%5)*.9)))
sfx('cry_spider',fr(26,lambda i:((74,96)[i&1]+i,4+i*.35) if (i//3)%2==0 else None,lambda i:(4,6+(i%3)*3)))
sfx('cry_knight',fr(34,lambda i:(per((50,53,49)[min(2,i//9)])+(i&1)*6,3+(i%9)*.8),lambda i:(5,11 if i%9<2 else 15)))
sfx('cry_wraith',fr(46,lambda i:(170+70*S_(i*.16)+4*S_(i*1.3),3+abs(i-14)*.28),lambda i:(4,12+abs(i-14)*.1)))
sfx('cry_eye',fr(32,lambda i:(330-90*S_(i*.5)*(1-i/40)+(i%4)*9,3+i*.32)))
sfx('cry_golem',fr(40,lambda i:(1000-i*3+(i%2)*20,3+abs(i-10)*.3),lambda i:(6,4+abs(i-10)*.33)))
sfx('cry_mimic',fr(30,lambda i:(640-i*13+(i%2)*40,4) if i<14 else (180+(i%4)*60,4+(i-14)*.6)))
sfx('cry_cskull',fr(32,lambda i:((210,255,190,280)[i%4]+i*3,4+i*.3),lambda i:(5,4+i*.33)))
sfx('cry_wyrm',fr(54,lambda i:(900-420*min(1,i/16)+max(0,i-22)*16+(i%2)*30,2+max(0,i-26)*.42),lambda i:(6,4+max(0,i-24)*.36)))
sfx('cry_lost',fr(44,lambda i:(per((64,63,59,58)[min(3,i//10)]),4+(i%10)*.5+i*.08),lambda i:(4,13)))
sfx('cry_winter',fr(64,lambda i:(per(58)-14*S_(i*.35)-min(i,20)*3+max(0,i-34)*7,2+max(0,i-36)*.42),lambda i:(5,7+abs(i-24)*.22)))
sfx('hit_soft',fr(14,lambda i:(520+i*34,1+i),lambda i:(6,2+i)))
sfx('hit_shell',fr(10,lambda i:((92,140)[i&1]+i*12,1+i*1.3),lambda i:(4,i*2)))
sfx('hit_metal',fr(22,lambda i:((63,81,52)[i%3],1+i*.6),lambda i:(4,2+i*3)))
sfx('hit_ghost',fr(20,lambda i:(140+i*16,3+i*.6),lambda i:(4,5+i*.5)))
sfx('hit_stone',fr(14,lambda i:(860+i*10,i),lambda i:(6 if i&1 else 5,i*.9)))
sfx('hit_wood',fr(11,lambda i:((400,460)[i&1]+i*20,1+i*1.2),lambda i:(5,1+i*2)))
sfx('hit_ice',fr(24,lambda i:(per((98,93,102,89)[i%4]),3+i*.5),lambda i:(4,1+i*1.2)))
sfx('warn',fr(30,lambda i:(per(57 if (i//5)%2 else 63),1+(i%5)*.9+i*.1)))
sfx('ally',fr(18,lambda i:(per((76,83,88)[min(2,i//4)]),3+i*.6)))
if __name__=='__main__':
    import sys;sys.path.insert(0,'tools');from config import SFX
    # bank A: UI tiles, effects and small tunes; bank B: the rest. each tune is (bank, address) via tables
    A=bytearray(open('build/ui_tiles.bin','rb').read());B=bytearray();sf=[]
    for n in SFX[1:]:sf.append(0x8000+len(A));A+=X[n]
    spr=0x8000+len(A);A+=open('build/sprites.bin','rb').read()   # companion frames ride along in bank A
    h='/* generated by tools/audio.py */\n#define AUDIO_BANK 4\n'+f'#define SPRITE_DATA 0x{spr:04X}\n';mb=[0];ma=[0]
    for n,d in sorted(M.items(),key=lambda x:-len(x[1])):
        t=B if len(B)+len(d)<=16384 else A;mb.append(4+(t is B));ma.append(0x8000+len(t));t+=d
        h+=f'#define MUS_{n.upper()} {len(mb)-1}\n';print(n,len(d),'B' if t is B else 'A')
    h+='#ifdef AUDIO_TABLES\nconst unsigned int sfx_tab[]={0'+''.join(f',0x{v:04X}' for v in sf)+'};\nconst unsigned char mus_bank[]={'+','.join(map(str,mb))+'};\nconst unsigned int mus_addr[]={'+','.join(map(str,ma))+'};\n#else\nextern const unsigned int sfx_tab[];extern const unsigned char mus_bank[];extern const unsigned int mus_addr[];\n#endif\n'
    h+=''.join(f'#define SFX_{n.upper()} {i}\n' for i,n in enumerate(SFX))
    print('audio A',len(A),'B',len(B));assert max(len(A),len(B))<=16384
    open('build/audio.bin','wb').write(A.ljust(16384,b'\0')+B.ljust(16384,b'\0'));open('src/audio_data.h','w').write(h)
