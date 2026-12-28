"""All original graphics for Leviadrift, drawn procedurally / from ASCII art."""
import numpy as np, random, math
from PIL import Image, ImageDraw, ImageFont
# ---------- helpers
def enc(t):
    out=bytearray()
    for y in range(8):
        for p in range(4):
            b=0
            for x in range(8): b=(b<<1)|((int(t[y,x])>>p)&1)
            out.append(b)
    return bytes(out)
def cut(img):
    h,w=img.shape
    return [img[y:y+8,x:x+8] for y in range(0,h,8) for x in range(0,w,8)]
def tall(img):   # order for 8x16 sprites: column by column, 16-line chunks
    h,w=img.shape; o=[]
    for y in range(0,h,16):
        for x in range(0,w,8): o+= [img[y:y+8,x:x+8],img[y+8:y+16,x:x+8]]
    return o
def rgb(r,g,b): return r|(g<<2)|(b<<4)
# ---------- parallax: every pixel row belongs to one depth layer
LAYERS="FFFFMMNNNFFMMMNFFFFFFMMMNFFFMMMN"
def parallax_base():
    rnd=random.Random(11); a=np.zeros((32,32),int)
    # far nebula wisps, ordered dither
    for y in range(32):
        if LAYERS[y]!='F': continue
        for x in range(32):
            n=math.sin(x*2*math.pi/32+y*.35)+.7*math.sin(2*x*2*math.pi/32-y*.6+1)
            if n>.85 and (x+y)&1: a[y,x]=4
            if n>1.35 and not (x&1) : a[y,x]=4
    for (x,y,c) in [(5,1,1),(22,10,2),(13,17,1),(27,19,1),(2,26,2),(18,3,1)]: a[y,x]=c
    for (x,y) in [(9,5),(25,12),(3,22),(17,29)]: a[y,x]=2
    a[22,2:5]=[1,3,1]; a[21,3]=1;a[23,3]=1
    a[29,17]=3
    a[7,19:22]=3; a[6,20]=2;a[8,20]=2; a[7,18]=2;a[7,22]=2     # near glint
    a[14,8:11]=[2,3,3]; a[24,24:27]=[2,3,3]; a[31,12:14]=[2,3]
    return a
def parallax_frames():
    a=parallax_base(); keep={'N':.5,'M':.75,'F':.875}; out=bytearray()
    for cam in range(256):
        f=np.empty_like(a)
        for y in range(32): f[y]=np.roll(a[y],int(cam*keep[LAYERS[y]]))
        for t in cut(f): out+=enc(t)
    return bytes(out)
# ---------- hull tiles. ramp 5(dark)..11(light), 12 = hazard accent, 13-15 glow cycle
T={}      # name -> 8x8 array
def put(name,img):
    h,w=img.shape
    if (h,w)==(8,8): T[name]=img; return
    for i,t in enumerate(cut(img)): T[f"{name}{i}"]=t
Y,X=np.mgrid[0:16,0:16]
def clampramp(a): return np.clip(np.round(a),5,11).astype(int)
def tex_scales():
    a=np.zeros((16,16))
    for cy,cx in [(8,0),(8,16),(0,8),(0,-8),(0,24),(-8,0),(-8,16)]:
        dy=Y-cy; dx=X-cx; m=(dx*dx/64+dy*dy/169<=1)&(dy>=0)
        v=9.2-dy*.22-dx*.12
        e=(dx*dx/64+dy*dy/169>.72)
        v=np.where(e,np.where(dx<1,6.8,5.0),v); v=np.where(e&(dx<-3),10,v)
        a=np.where(m,v,a)
    a[a<5]=5
    return clampramp(a)
def tex_plates():
    a=np.full((16,16),8.); a[0,:]=10;a[:,0]=10;a[15,:]=5;a[:,15]=5
    a[1:15,1:15]=8; a[8,1:15]=6; a[9,1:15]=9
    for y,x in [(3,3),(3,12),(12,3),(12,12)]: a[y,x]=10;a[y+1,x+1]=5
    return clampramp(a)
def tex_skin():   # calm, pebbled whale hide
    a=np.full((16,16),7.)
    for cx,cy,r in [(3,3,3.2),(11,2,2.6),(7,8,2.8),(14,9,3.),(2,12,2.6),(10,14,2.8)]:
        for ox in(-16,0,16):
            for oy in(-16,0,16):
                dx=X-cx-ox;dy=Y-cy-oy;d=np.hypot(dx,dy)
                a=np.where(d<r,8,a); a=np.where((d<r)&(d>r-1.1)&(dx+dy<-1),9,a); a=np.where((d<r)&(d>r-1.1)&(dx+dy>1.5),6,a)
    return clampramp(a)
def tex_lattice():
    d=np.minimum((X+Y)%16,(X-Y)%16); a=np.full((16,16),7.)
    a[(X+Y)%16<2]=8; a[(X-Y)%16<2]=9; a[(X+Y)%16==2]=5; a[(X-Y)%16==2]=5
    return clampramp(a)
for i,t in enumerate([tex_scales(),tex_plates(),tex_skin(),tex_lattice()]):
    put(f"tex{i}_",t); put(f"shd{i}_",np.clip(t-3,5,11))
# hull rim
def prof(d): return [11,11,9,8,6,8,8,7][d] if d<8 else 8
top=np.array([[0]*16 if y<1 else [prof(y-1)]*16 for y in range(8)]); top[5,::8]=5;top[6,::8]=10
bot=np.array([[{0:8,1:8,2:6,3:9,4:7,5:6,6:5,7:0}[y]]*16 for y in range(8)]); bot[1,::8]=10
put("top",top);put("bot",bot)
lef=top[:,:8].copy()*0+np.array([prof(x-1) if x else 0 for x in range(8)])[None,:]
rig=np.zeros((8,8),int)+np.array([8,8,6,9,7,6,5,0])[None,:]
lef[3,5]=5; rig[3,1]=10
put("lef",lef);put("rig",rig)
for n,cy,cx in [("ctl",7,7),("ctr",7,0),("cbl",0,7),("cbr",0,0)]:
    y,x=np.mgrid[0:8,0:8]; d=np.hypot(y-cy,x-cx); lit={"ctl":0,"ctr":1,"cbl":1.6,"cbr":3.5}[n]
    v=np.where(d>7.3,0,np.where(d>5.6,11-lit*1.4,np.where(d>4.4,9-lit*.8,np.where(d>3.5,6,8))))
    put(n,v.astype(int))
for n,cy,cx in [("itl",0,0),("itr",0,7),("ibl",7,0),("ibr",7,7)]:
    y,x=np.mgrid[0:8,0:8]; d=np.hypot(y-cy,x-cx); hi=11 if n in("ibr",) else 9 if n!="itl" else 7
    put(n,np.where(d<1.2,0,np.where(d<3,hi,np.where(d<4,6,8))).astype(int))
# ribs (vertical bone, open space both sides) and backbone
rx=np.array([0,0,7,9,10,11,11,10,10,9,8,7,6,5,0,0]); rib=np.tile(rx,(16,1)); rib[7,3:12]-=2; rib[8,3:12]=np.minimum(rib[8,3:12]+1,11)
put("rib",rib)
sp=np.zeros((16,16),int); pr=[0,7,10,11,11,10,9,9,8,8,7,7,6,6,5,0]
for y in range(16): sp[y]=pr[y]
sp[1:15,0]=5; sp[1:15,1]=11; sp[2:14,14:16]=np.maximum(sp[2:14,14:16]-2,5)
put("spine",sp)
# hazard horns (solid): accent crest + bright cap + dark face
def horn(kind):
    a=np.zeros((8,16),int); px=[5,12,12,11,11,10,10,9,9,8,8,7,7,6,5,5]
    a[:]=px
    a[:,6:9]=np.where((np.arange(8)[:,None]%8)<4,12,11)
    if kind=="cap":
        for y in range(8):
            w=[5,3,2,1,1,0,0,0][y]; a[y,:w]=6; a[y,16-w:]=6
            a[y,w]=12; a[y,15-w]=7
        a[0,5:11]=12;a[1,4:12]=12;a[2,4:11]=11
    if kind=="end":
        for y in range(8):
            w=[0,0,0,1,1,2,3,5][y]; a[y,:w]=5; a[y,16-w:]=5; a[y,w]=12
        a[6,3:13]=6;a[7,5:11]=5; a[5,2:14]=7
    return a
for k in("cap","mid","end"): put("horn"+k,horn(k))
R=np.hypot(X-7.5,Y-7.5); lit=((7.5-X)+(7.5-Y))/15
def disc(r,base,gain): return np.clip(np.round(base+gain*lit),5,11)
def onhull(a,mask): b=tex_skin()*0+7; b=np.where(mask,a,b); b=np.where((~mask)&(np.hypot(X-9,Y-9)<8),5,b); return b.astype(int)
pod=disc(6,8.5,5); pod=np.where(R<2.2,4,pod); pod=np.where((R>=2.2)&(R<3.2),5,pod); put("pod",onhull(pod,R<6.6))
seal=np.where(R<2,15,np.where(R<3.6,14,np.where(R<5.2,13,0))); ang=np.arctan2(Y-7.5,X-7.5)
seal=np.where(R>=5.2,np.where(np.sin(ang*4)>0,12,5),seal); put("seal",onhull(seal,R<7.6))
cr=np.where(R<4.2,0,np.where(lit>0,5,9)); cr=np.where((R>=5.6),np.where(np.sin(ang*7+1)>.2,6,7),cr); put("crat",onhull(cr,R<7.4))
vent=np.where(R<3,0,np.where(R<4.2,13,np.where(R<5.4,6,disc(7,8.5,5)))); put("vent",onhull(vent,R<7.4))
eye=np.where(R<2,0,np.where(R<4,4,np.where(R<5.5,3,disc(7,8,5)))); eye[5,5]=3; put("eye",onhull(eye,R<7.2))
YY,XX=np.mgrid[0:32,0:32]; RR=np.hypot(XX-15.5,YY-15.5); AA=np.arctan2(YY-15.5,XX-15.5)
g=np.where(RR<11,np.where(np.abs(np.sin(AA*2.5+RR*.25))<.25,5,8),np.where(RR<12.5,5,np.where(RR<15,np.where(XX+YY<31,11,7),7)))
o=np.where(RR<11,13+((RR*.55+AA*3/(2*np.pi)*1)%3).astype(int),np.where(RR<12.5,12,np.where(RR<15,np.where(XX+YY<31,11,7),7)))
put("gatc",g);put("gato",o)
# ---------- sprites
C=dict(zip(".KdbcWYORMPgGsS#",range(16)))
SPR_PAL=[0,rgb(0,0,1),rgb(0,1,2),rgb(0,2,3),rgb(1,3,3),rgb(3,3,3),rgb(3,3,0),rgb(3,2,0),rgb(3,0,0),rgb(3,1,2),rgb(2,0,2),rgb(0,2,1),rgb(2,3,1),rgb(1,1,1),rgb(2,2,2),rgb(0,0,0)]
def art(s): 
    r=s.split(); assert len({len(q) for q in r})==1,[len(q) for q in r]; return np.array([[C[c] for c in q] for q in r])
def vm(a): return np.vstack([a,a[::-1]])
def hm(a): return np.hstack([a,a[:,::-1]])
ship=vm(art("""
...cWb..................
....cWcb................
.....bccb...cWb.........
......bccb...ccb........
.d.....bccd..bccd.......
.dddddddSccdSSbccd......
YOdSWSSSSWWWSSSSccbd....
OYRSWWWWWWYYYWWGGGWWcbd."""))
shipb=ship.copy(); shipb[7:9,0:3]=[C['.'],C['O'],C['R']]; shipb[6,0]=0; shipb[9,0]=0
def squeeze(a,w):
    o=np.zeros_like(a); W=a.shape[1]; x0=(W-w)//2
    for x in range(w): o[:,x0+x]=a[:,int((x+.5)*W/w)]
    return o
def bank(a):  # banked: compress wings vertically
    o=np.zeros_like(a)
    for y in range(3,13): o[y]=a[int((y-3+.5)*1.6)]
    return o
ray=vm(art("""
......PM........
.....PMMP.......
....PMMMMP......
....PMRMMMP.....
...PPMRRMMMP....
P.PPMMRRMMMMYP..
MPMMMWWMMMMKYMP.
PMMMWWWWMMMMMMMP"""))
ray2=vm(art("""
................
......PP........
.....PMMMP......
....PMRMMMMP....
P..PPMRRMMMMPP..
MPPPMMRRMMMMYMP.
PMMMMWWMMMMKYMP.
...PMWWWMMMMMMMP"""))
mite=hm(vm(art("""
...gg...
..gG....
.gG...gG
gG...gGG
g...gGYY
...gGYOO
..gGYORR
..GGYORW""")))
mite2=hm(vm(art("""
........
.gg...gg
.gGg.gGG
..gGgGYY
...gGYOO
..gGYORR
.gGYORRW
.GGYORWW""")))
moth=hm(art("""
.......K
SS....KY
SWSs..OY
sSWSs.OO
.sSWSsRO
.sWOWSRO
..sOOWRR
..sSWSRO
...sSsRO
..sSWsRR
.sSOSs.O
.sSWs..R
..ss...O
.......R
........
........"""))
moth2=hm(art("""
.......K
......KY
......OY
....ssOO
..sSSSRO
.sSWWSRO
sSWOOWRR
sWWOWSRO
sSSSWsRO
.sssSsRR
...sSSsO
...sSWsR
....sSsO
.....ssR
........
........"""))
spore=hm(vm(art("""
.......R
..R...RO
...RRROO
...ROOYY
..ROYYWW
..ROYWWW
.ROYWWMM
RORYWMPP""")))
def boom(i,n=16):
    y,x=np.mgrid[0:n,0:n]; r=np.hypot(x-n/2+.5,y-n/2+.5)*16/n; rnd=np.random.RandomState(i+3).rand(n,n)
    R0=[4.5,7,8.2,8.4][i]; inner=[0,1.5,4,6][i]
    v=np.where(r<R0-3.5,5,np.where(r<R0-2,6,np.where(r<R0-.8,7,8)))
    m=(r<R0-rnd*1.6)&(r>=inner-rnd)&(rnd>[0,.05,.25,.6][i]); return np.where(m,v,0)
shot=np.zeros((16,8),int)
for y in(3,12): shot[y]=[4,4,5,5,5,5,5,6]; shot[y+1,1:7]=3
eshot=np.zeros((16,8),int); eshot[5:11,1:7]=[[0,8,8,8,8,0],[8,7,7,7,7,8],[8,7,5,5,7,8],[8,7,5,5,7,8],[8,7,7,7,7,8],[0,8,8,8,8,0]]
shadow=np.zeros((16,16),int); sm=squeeze(ship,24)[:,3:19]; shadow[(sm>0)]=15
F=lambda a:a[:,::-1]
SPRITES=[("SHIP_R",ship),("SHIP_R2",shipb),("SHIP_L",F(ship)),("SHIP_L2",F(shipb)),("BANK_R",bank(ship)),("BANK_L",F(bank(ship))),
 ("TURN_R",squeeze(ship,14)),("TURN_M",squeeze(ship,6)),("TURN_L",F(squeeze(ship,14))),
 ("RAY_R",ray),("RAY_R2",ray2),("RAY_L",F(ray)),("RAY_L2",F(ray2)),("MITE",mite),("MITE2",mite2),("MOTH",moth),("MOTH2",moth2),
 ("SPORE",spore),("SPORE2",np.rot90(spore)),("BOOM",np.hstack([boom(i) for i in range(4)])),("SHOT_R",shot),("SHOT_L",F(shot)),("ESHOT",eshot),("SHADOW",shadow),("SHADOW_L",F(shadow))]
# ---------- font: generic 5x7 letterforms, thickened
F5="""0:0E 11 13 15 19 11 0E|1:04 0C 04 04 04 04 0E|2:0E 11 01 06 08 10 1F|3:1F 02 04 02 01 11 0E|4:02 06 0A 12 1F 02 02|5:1F 10 1E 01 01 11 0E|6:06 08 10 1E 11 11 0E|7:1F 01 02 04 08 08 08|8:0E 11 11 0E 11 11 0E|9:0E 11 11 0F 01 02 0C
A:0E 11 11 1F 11 11 11|B:1E 11 11 1E 11 11 1E|C:0E 11 10 10 10 11 0E|D:1E 11 11 11 11 11 1E|E:1F 10 10 1E 10 10 1F|F:1F 10 10 1E 10 10 10|G:0E 11 10 17 11 11 0F|H:11 11 11 1F 11 11 11|I:0E 04 04 04 04 04 0E|J:07 02 02 02 02 12 0C|K:11 12 14 18 14 12 11|L:10 10 10 10 10 10 1F|M:11 1B 15 15 11 11 11|N:11 19 15 13 11 11 11|O:0E 11 11 11 11 11 0E|P:1E 11 11 1E 10 10 10|Q:0E 11 11 11 15 12 0D|R:1E 11 11 1E 14 12 11|S:0F 10 10 0E 01 01 1E|T:1F 04 04 04 04 04 04|U:11 11 11 11 11 11 0E|V:11 11 11 11 11 0A 04|W:11 11 11 15 15 1B 11|X:11 11 0A 04 0A 11 11|Y:11 11 0A 04 04 04 04|Z:1F 01 02 04 08 10 1F
.:00 00 00 00 00 0C 0C|,:00 00 00 00 0C 04 08|-:00 00 00 1F 00 00 00|!:04 04 04 04 04 00 04|':04 04 08 00 00 00 00|/:01 01 02 04 08 10 10|+:00 04 04 1F 04 04 00|>:10 18 1C 1E 1C 18 10|<:01 03 07 0F 07 03 01|(:02 04 08 08 08 04 02|):08 04 02 02 02 04 08|*:04 15 0E 1F 0E 15 04"""
WIDE={'M':[0x63,0x77,0x7F,0x6B,0x63,0x63,0x63],'W':[0x63,0x63,0x63,0x6B,0x7F,0x77,0x63],'N':[0x63,0x73,0x7B,0x6F,0x67,0x63,0x63]}
def font():
    g={}
    for e in F5.replace("\n","|").split("|"): g[e[0]]=[int(v,16) for v in e[2:].split()]
    g[':']=[0,12,12,0,12,12,0]
    out=[]
    for c in range(32,96):
        t=np.zeros((8,8),int)
        for y,b in enumerate(g.get(chr(c),[0]*7)):
            b=WIDE[chr(c)][y] if chr(c) in WIDE else (b<<2)|(b<<1)
            for x in range(8):
                if b>>(7-x)&1: t[y+1,x]=3 if y<4 else 2
        out.append(t)
    return out
def logo():
    W,H=240,40; f=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",40)
    big=Image.new("L",(420,60),0); d=ImageDraw.Draw(big); d.text((4,4),"LEVIADRIFT",font=f,fill=255); bb=big.getbbox()
    m=np.array(big.crop(bb).resize((W-14,H-6),Image.LANCZOS))>120
    M=np.zeros((H,W),bool)
    for y in range(H-6):
        s=int((H-6-y)*.22); M[y+2,s+2:s+2+m.shape[1]]=m[y][:W-s-2]
    a=np.zeros((H,W),int)
    for y in range(H):
        for x in range(W):
            if M[y,x]:
                wave=21+2.5*math.sin(x/9)
                a[y,x]=min(11,6+int(y/3.6)) if y<wave-1 else (3 if y<wave+1 else 12 if y<31 else 13)
    e=np.zeros_like(M); 
    e[1:]|=M[:-1]; e[:,1:]|=M[:,:-1]; e[1:,1:]|=M[:-1,:-1]; e[2:,2:]|=M[:-2,:-2]
    a[(e)&(~M)]=5
    return a
