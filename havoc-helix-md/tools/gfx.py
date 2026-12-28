"""everything drawn besides the circuits: writes res/*.bin and src/gfx.h"""
import numpy as np,struct
from font import G
from sprites import *
from track import Track
import side
R='../res/';H=[]
def w(n,b):open(R+n+'.bin','wb').write(b);print(n,len(b))
def rgbw(l):return int(l[2])<<9|int(l[1])<<5|int(l[0])<<1
rgbv=lambda q,p,bg=(60,70,90):(lambda c:c[q].astype(np.uint8))(np.vstack([[bg],PR[p][1:]]))
SHOW=[]
def cells(o):h,wd=o.shape;return o.reshape(h//8,8,wd//8,8).swapaxes(1,2).reshape(-1,64)
# ---------- fonts ----------
CH=[chr(32+i) for i in range(64)]
def bold(ch):
    g=np.zeros((7,6),bool)
    if ch in G:
        for y in range(7):
            for x in range(5):
                if G[ch][y]>>(4-x)&1:g[y,x]=1
    return g
f8=b''
for ch in CH:                                   # panel font: white over panel blue, light drop shade
    t=np.full((8,8),2,np.uint8);g=bold(ch)
    for y in range(7):
        for x in range(5):
            if g[y,x]:t[y,x+1]=5 if y<4 else 4
    f8+=planar(t)
w('font8',f8)
f16=b''
RAMP={'gold':[5,5,11,11,11,10,10,10,10,9,9,9,9,9],'ice':[5]*6+[4]*8}
def tall(ch,ramp):
    t=np.zeros((16,8),np.uint8);g=np.repeat(bold(ch),2,0);m=np.zeros((16,8),bool);m[1:15,1:7]=g
    d=m.copy()
    for dy in(-1,0,1):
        for dx in(-1,0,1):d|=np.roll(np.roll(m,dy,0),dx,1)
    d[:,0]&=True;t[d]=1
    for y in range(16):
        for x in range(8):
            if m[y,x]:t[y,x]=ramp[min(max(y-1,0),13)]
    return t
for r in('ice','gold'):
    im=[]
    for ch in CH:t=tall(ch,RAMP[r]);f16+=planar(t[:8])+planar(t[8:]);im.append(t)
    SHOW.append(rgbv(np.hstack(im),0))
w('font16',f16)
# ---------- dashboard ----------
W_,H_=320,48;P=np.full((H_,W_),2,np.uint8);P[0]=4;P[1]=3;P[2]=13;P[47]=1
for x in range(0,320,4):P[3:5,x:x+1]=1
def inset(x,y,wd,h):P[y:y+h,x:x+wd]=1;P[y-1,x-1:x+wd+1]=13;P[y+h,x-1:x+wd+1]=3;P[y-1:y+h+1,x-1]=13;P[y-1:y+h+1,x+wd]=3
def text(x,y,s,c=4):
    for i,ch in enumerate(s):
        g=bold(ch)
        for j in range(7):
            for k in range(5):
                if g[j,k]:P[y+j,x+i*6+k]=c
inset(54,15,28,26);inset(94,15,28,26);inset(176,25,64,6);inset(176,33,64,6);inset(246,15,52,26)
text(58,6,'POS',10);text(98,6,'LAP',10);text(144,9,'TIME',10);text(144,25,'HULL',8);text(144,33,'VOLT',14);text(144,41,'BEST',3);text(300,33,'KMH',10)
P[32:39,72:82]=1;text(72,32,'/6',4);text(112,32,'/3',4);text(256,6,'SPEED',10)
def uniq(tl,T,Mp):
    for t in tl:
        k=t.tobytes()
        if k not in Mp:Mp[k]=len(T);T.append(t)
        yield Mp[k]
T=[];Mp={};pm=list(uniq(cells(P),T,Mp));w('panel',b''.join(planar(t) for t in T));w('panelmap',bytes(pm));H.append(f'#define PANEL_TILES {len(T)}');assert len(T)<256
SHOW.append(rgbv(P,0))
def big(ch):
    t=np.full((24,16),1,np.uint8);g=bold(ch)
    for y in range(7):
        for x in range(5):
            if g[y,x]:t[1+y*3:4+y*3,x*3:x*3+3]=[5,5,11,11,10,10,9][y]
    t[21:23]=np.where(t[20:21]>1,12,1);return t
bg=[big(c) for c in '0123456789 '];w('digits',b''.join(planar(c) for t in bg for c in cells(t)));SHOW.append(rgbv(np.hstack(bg),0))
bars=b'';bi=[]
for cs in((11,10,8,7),(5,15,15,2),(5,14,14,13),(11,11,9,12)):   # hull low, hull ok, volt, speed
    for f in range(9):
        t=np.full((8,8),1,np.uint8);t[1:7,:f]=np.array([cs[0],cs[1],cs[1],cs[2],cs[2],cs[3]])[:,None]
        if f<8:t[1:7,f:]=np.where((np.arange(6)[:,None]+np.arange(8-f)[None])%4==0,2,1)
        bars+=planar(t);bi.append(t)
w('bars',bars);SHOW.append(rgbv(np.hstack(bi),0))
# minimaps, one per base circuit, 40x48
Ts=[Track(i) for i in range(3)];mm=b''
import cairocffi as cr
for T_ in Ts:
    x,y=side.mmap(T_);t=np.full((48,40),1,np.uint8);t[0]=4;t[1]=3;t[2]=13;t[47]=1
    for c,wd in((13,4.6),(4,2.4)):
        s=cr.ImageSurface(cr.FORMAT_A8,40,48);q=cr.Context(s);q.set_line_width(wd);q.set_line_join(cr.LINE_JOIN_ROUND);q.move_to(x[0],y[0]);[q.line_to(a,b) for a,b in zip(x[1:],y[1:])];q.close_path();q.stroke()
        a=np.frombuffer(s.get_data(),np.uint8).reshape(48,-1)[:,:40];t[a>120]=c
    x0,y0=int(x[0]),int(y[0]);t[y0-2:y0+3,x0]=8
    mm+=b''.join(planar(c) for c in cells(t));SHOW.append(rgbv(t,0))
w('minimap',mm)
# ---------- effects (16x16, column order) ----------
def spr16(o):return hw(o)
fx=b'';fl=[]
def shards(seed,n,cols,sc,sp,box=(1,1,1)):
    rs=np.random.RandomState(seed);m=Mesh()
    for j in range(n):
        q=rs.uniform(-1,1,3)*sp;a=rs.normal(size=(3,3));a/=np.linalg.norm(a,axis=1)[:,None];m.tri(*[q+w_*sc*np.array(box) for w_ in a],cols[j%len(cols)])
    return m
def disc(rs,c,r0):
    t=np.zeros((16,16),np.uint8);yy,xx=np.indices((16,16))
    for k in range(7):
        a=rs.uniform(0,6.3);d=rs.uniform(0,r0*.55);r=rs.uniform(.4,.75)*r0;q=((xx-7.5-np.cos(a)*d)**2+(yy-7.5-np.sin(a)*d)**2)<r*r;t[q]=c[1]
        q=((xx-7.5-np.cos(a)*d+1)**2+(yy-7.5-np.sin(a)*d+1.5)**2)<r*r*.55;t[q]=c[0]
    return t
for k in(1,2):fl.append(quant(shot(shards(k,5+k,[LYEL,WH,YEL],1.2,1.7,(1,.5,1)),16,16,8,8,2.6,0,0,selflit=True),0,.3))
for k,(c,r) in enumerate((((4,3),4.5),((4,3),6.2),((3,2),7.2))):fl.append(disc(np.random.RandomState(9+k),c,r))
for k in range(3):   # boost flames: tapering tongues
    t=np.zeros((16,16),np.uint8);L_=[15,12,14][k]
    for y in range(L_):
        r=5.2*(1-y/L_)**.8+(.8 if (y+k)%3==0 else 0)
        for x in range(16):
            d=abs(x-7.5)
            if d<r*.35:t[y,x]=5
            elif d<r*.65:t[y,x]=11
            elif d<r*.85:t[y,x]=10
            elif d<r:t[y,x]=9 if y<L_*.7 else 8
    fl.append(t)
for a,b in((11,9),(8,6),(5,4)):      # rival-behind arrows
    t=np.zeros((16,16),np.uint8)
    for y in range(11):
        h=y*.75
        for x in range(16):
            d=abs(x-7.5)
            if d<h+1.2 and not(y>6 and d<(y-6)*1.0):t[y+2,x]=1 if d>=h+.1 or y==0 else(a if x<8 else b)
    fl.append(t)
for t in fl:fx+=spr16(t)
SHOW.append(rgbv(np.hstack(fl),0));
sm=[]
def dot(rows,c):
    t=np.zeros((8,8),np.uint8)
    for y,r in enumerate(rows):
        for x,ch in enumerate(r):
            if ch!='.':t[y,x]=c[int(ch)]
    return t
sm.append(dot(['.11.','1001','1001','.11.'],(5,4)));sm.append(dot(['.0','01'],(5,4)));sm.append(dot(['.....0','....0.','...0..','..1...','.1....'],(9,8)));   # flake, small flake, streak placeholder
sm.append(dot(['000','010','000'],(1,11)));sm.append(dot(['000','010','000'],(1,8)))   # minimap dots: you, rival
sm.append(dot(['11','10'],(12,10)))                                                    # sand
for t in sm:fx+=planar(t)
w('fx',fx);H.append(f'#define FX_TILES {len(fx)//32}')
# ---------- countdown ----------
def word3d(txt,s,depth,ramp,sidec):
    m=Mesh();n=len(txt);x0=-(n*6-1)*s/2
    for i,ch in enumerate(txt):
        g=bold(ch)
        for y in range(7):
            for x in range(5):
                if g[y,x]:px=x0+(i*6+x+.5)*s;py=(3-y)*s;m.box((px,py,0),(s*1.001,s*1.001,depth),(sidec,sidec,ramp[y]))
    return m
def flat(m,W,H,cx,cy,scale,yaw,elev,pal):return quant(shot(m,W,H,cx,cy,scale,yaw,elev,selflit=True,dist=60),pal,.5)
def outline(o):
    m=o>0;d=m.copy()
    for dy in(-1,0,1):
        for dx in(-1,0,1):d|=np.roll(np.roll(m,dy,0),dx,1)
    q=o.copy();q[d&~m]=1;return q
gold=[(255,255,255),(255,255,190),(255,255,109),(255,219,60),(255,182,0),(255,140,0),(255,109,0)];ice=[(255,255,255),(255,255,255),(219,240,255),(146,219,255),(110,190,255),(73,146,255),(50,110,220)]
cd=[outline(flat(word3d(t,1,2.2,gold,(110,0,30)),32*len(t) if t!='GO' else 64,32,16 if t!='GO' else 32,17,3.7,-14,12,0)) for t in('3','2','1','GO')]
w('count',b''.join(hw(t) for t in cd));SHOW.append(rgbv(np.hstack(cd),0))
# ---------- title logo: two 160x48 rows ----------
lg=[outline(flat(word3d('HAVOC',1,3.2,gold,(109,20,20)),160,48,79,25,5.0,-9,10,0)),outline(flat(word3d('HELIX',1,3.2,ice,(36,36,100)),160,48,79,25,5.0,9,10,1))]
w('logo',b''.join(hw(t) for t in lg));SHOW.append(np.hstack([rgbv(lg[0],0),rgbv(lg[1],1)]))
# ---------- sky objects per track variant: 64x64 sun, 64x24 cloud, 48x16 cloud, 2 stars = 64+24+12+2 tiles ----------
B4=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.
yy,xx=np.indices((64,64));rr=np.hypot(xx-31.5,yy-31.5);DT=np.tile(B4,(16,16))
def sun(r,cols,glow=None,stripes=False,craters=0):
    t=np.zeros((64,64),np.uint8)
    if glow:
        g=np.clip(1-(rr-r)/(31-r),0,1)**1.6*.75;t[(g>DT)&(rr<31.5)]=glow
    v=(yy-(31.5-r))/(2*r)*(len(cols)-1);k=np.clip(np.floor(v+DT),0,len(cols)-1).astype(int);m=rr<r;t[m]=np.array(cols)[k][m]
    if stripes:
        for i,y in enumerate((36,41,46,51,56)):t[y:y+1+i//1,:]=np.where(m[y:y+1+i],0,t[y:y+1+i])
    rs=np.random.RandomState(3)
    for _ in range(craters):
        a,b=rs.uniform(31-r*.6,31+r*.6,2);q=np.hypot(xx-a,yy-b)<rs.uniform(1.5,4.5);t[q&m]=cols[-1]
    return t
def cloud(W,H,c,seed):
    rs=np.random.RandomState(seed);t=np.zeros((H,W),np.uint8);y,x=np.indices((H,W));B=[]
    for k in range(int(W/5)):
        u=rs.uniform(.12,.88);r=rs.uniform(.22,.42)*H*(1-abs(u-.5)*1.1)+1.5;B.append((u*W,H-3-r*rs.uniform(.5,1.3),r))
    m=np.zeros((H,W),bool)
    for a,b,r in B:m|=((x-a)**2+((y-b)*1.15)**2)<r*r
    m[H-2:]=0;sh=np.roll(m,3,0)&np.roll(m,2,1);h=np.tile(B4,(H//4+1,W//4+1))[:H,:W]
    t[m]=c[0];v=y/H;t[m&(v>.45+h*.35)]=c[1];t[m&(v>.72+h*.25)]=c[2];return t
sk=[];info=[]
SK=[(sun(17,[5,5,11,11],10),0,(5,5,4),1,1),(sun(18,[5,5,4,4],None,False,7),1,(8,7,6),1,0),(sun(18,[5,11,11,10],9),0,(5,5,4),1,1)]
SK+=[(sun(27,[11,10,10,9,9,8,7],None,True),0,(9,8,7),0,1),(sun(20,[5,11,11],11),0,(5,4,4),1,1),(sun(14,[5,5,4],9,False,5),1,(8,7,6),1,0)]
SK[1]=(sun(27,[5,11,11,11,10],None,True),1,(8,7,6),1,0)
for k,(s,sp,cc,cp,cl) in enumerate(SK):
    st=[dot(['..1..','..0..','10001','..0..','..1..'],(5,8 if 1 else 4)),dot(['0'],(9,))];a=cloud(64,24,cc,k+1);b=cloud(48,16,cc,k+20);sk.append(hw(s)+hw(a)+hw(b)+planar(st[0])+planar(st[1]))
    info.append((sp,cp,cl));SHOW.append(np.hstack([rgbv(s,sp,(90,130,200)),np.vstack([rgbv(a,cp,(90,130,200)),np.full((40,64,3),90,np.uint8)])]))
w('skyobj',b''.join(sk));H.append('#define SKYOBJ_TILES %d'%(len(sk[0])//32));H.append('#define SKYOBJ_INFO {'+','.join('{%d,%d,%d}'%i for i in info)+'}')
# ---------- cars ----------
pc=b''
for a,p in zip(PLAYERS,PPAL):
    for v in player_views(car(*a),p):pc+=hw(v)
w('players',pc)
rv=b'';ofs=[];n=0
for li,(a,p) in enumerate(zip(RIVALS+[GHOST],RPAL+[1])):
    M=car(*a)
    for sz in range(10):
        if li==0:ofs.append(len(rv)//32)
        for v in rival_views(M,p,sz,li==5):rv+=hw(v)
    if li==0:n=len(rv)//32
w('rivals',rv);bm=b'';bo=[]
for sz in range(10):
    bo.append(len(bm)//32);W,Hh=CEL[sz][0]*8,CEL[sz][1]*8
    for k in range(6):bm+=hw(quant(shot(boom(k),W,Hh,W/2,Hh-4*SCL[sz],SC*SCL[sz]*.9,0,8,selflit=True),0,.35))
for k in range(6):bm+=hw(quant(shot(boom(k),56,48,28,40,SC,0,8,selflit=True),0,.35)) if k==0 else hw(quant(shot(boom(k),56,48,28,40,SC,0,8,selflit=True),0,.35))
w('booms',bm);H.append(f'#define RV_TILES {n}');H.append('#define RV_OFS {%s}'%','.join(map(str,ofs)));H.append('#define BM_OFS {%s}'%','.join(map(str,bo)));H.append('#define PBOOM_OFS %d'%(len(bm)//32-6*42))
H.append('#define RV_CEL {%s}'%','.join('{%d,%d}'%c for c in CEL));H.append('#define RV_PAL {%s}'%','.join(str(x+2) for x in RPAL+[1]));H.append('#define PL_PAL {%s}'%','.join(str(x+2) for x in PPAL))
H.append('#define RV_SIZEFOR {%s}'%','.join(str(int(np.argmin([abs(np.log(max(m,.5)*2/61.)-np.log(s)) for s in SCL]))) for m in range(64)))
# turntable: 13 angles 0..180, 144x88; the other half is mirrored. colours 14/15 of PAL3 are avoided (shadow/highlight operators)
tt=b''
sv=PR[1].copy();PR[1][14:]=-999
for q,(a,p) in enumerate(zip(PLAYERS,PPAL)):
    M=car(*a)
    for k in range(13):
        o=quant(shot(M,144,88,72,66,33,k*15,17),p);tt+=hw(o)
        if k in(1,5):SHOW.append(rgbv(o,p))
PR[1][:]=sv
w('turn',tt)
w('sprpal',struct.pack('>32H',*[rgbw(l) for l in P2+P3]))
open('../src/gfx.h','w').write('/* generated by tools/gfx.py */\n'+'\n'.join(H)+'\n')
from PIL import Image
Wm=max(x.shape[1] for x in SHOW);Image.fromarray(np.vstack([np.pad(x,((0,2),(0,Wm-x.shape[1]),(0,0))) for x in SHOW])).resize((Wm*2,sum(x.shape[0]+2 for x in SHOW)*2),0).save('../shots/gfx.png');print(Wm,len(SHOW))
