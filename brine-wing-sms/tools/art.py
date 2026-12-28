"""Original Brinewing art, drawn procedurally / as pixel maps. Only explosion + bead frames come from
Daniel Cook's CC-BY 3.0 'Remastered Tyrian Graphics' (converted to the SMS palette)."""
import numpy as np, math, random
from PIL import Image
import os
PACK=os.environ.get('PACK','pack/Remastered Tyrian Graphics')+'/'
def rgb(r,g,b): return r|g<<2|b<<4
SPR=[(0,0,0),(0,0,0),(1,1,1),(2,2,2),(3,3,3),(0,1,1),(0,2,2),(1,3,3),(2,0,0),(3,1,0),(3,2,0),(3,3,1),(1,0,2),(2,1,3),(1,3,1),(3,1,2)]
HUDC=[(0,1,2),(3,1,1),(3,2,0),(3,3,3)]
BGP=[ # 0 black, 1-5 distance layers, 6-11 terrain, 12-15 HUD
 [(0,0,0),(0,0,1),(0,0,2),(0,1,1),(0,1,2),(0,2,2),(1,0,1),(2,0,1),(2,1,1),(3,1,1),(3,2,1),(3,3,2)]+HUDC,
 [(0,0,0),(1,0,0),(2,0,0),(0,0,0),(1,0,1),(3,1,0),(0,0,1),(1,1,1),(1,1,2),(2,2,2),(2,2,3),(3,3,3)]+HUDC,
 [(0,0,0),(0,0,1),(1,0,1),(1,0,2),(1,1,2),(2,1,3),(1,0,0),(1,1,0),(2,1,0),(3,2,0),(3,3,1),(3,3,3)]+HUDC]
def tile(a):  # 8x8 index array -> 32 bytes planar
    o=bytearray()
    for y in range(8):
        for p in range(4):
            v=0
            for x in range(8): v|=((int(a[y][x])>>p)&1)<<(7-x)
            o.append(v)
    return bytes(o)
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.0

# ---------- distance layers ----------
def wrapd(a,b,n=32):
    d=abs(a-b)%n; return min(d,n-d)
def far_layers(L):
    if L>2: return more.far(L)
    deep=np.full((32,32),1); mid=np.full((32,32),-1); R=random.Random(40+L)
    if L==0:
        for y in range(32):
            for x in range(32):
                v=math.sin((x+3*math.sin(y*math.pi/8))*math.pi/8)+math.sin((y+3*math.sin(x*math.pi/8+1))*math.pi/8)
                if abs(v)<.22: deep[y][x]=2
        # drifting frond clumps + bubbles
        for cx,cy,s in((7,8,1),(23,22,-1)):
            for k in range(-3,4):
                a=-math.pi/2+k*.42*s; ln=8-abs(k)
                for t in np.arange(0,ln,.4):
                    x=int(cx+math.cos(a+t*.05*s)*t)%32; y=int(cy+math.sin(a+t*.05*s)*t+3)%32
                    mid[y][x]=5 if t>ln-2 else 4 if (k%2==0) else 3
                    mid[y][(x+1)%32]=3
        for cx,cy,r in((25,5,2),(12,25,1.6),(3,20,1)):
            for y in range(32):
                for x in range(32):
                    d=math.hypot(wrapd(x,cx),wrapd(y,cy))
                    if d<=r and d>r-1.2: mid[y][x]=5
    elif L==1:
        P=[(R.random()*32,R.random()*32) for _ in range(9)]
        for y in range(32):
            for x in range(32):
                d=sorted(math.hypot(wrapd(x,a),wrapd(y,b)) for a,b in P)
                if d[1]-d[0]<1.0: deep[y][x]=5
                elif d[1]-d[0]<2.6: deep[y][x]=2
        for cx,cy,r in((8,9,6.5),(24,24,7.2),(25,6,3),(9,26,3.4)):
            for y in range(32):
                for x in range(32):
                    dx=(x-cx+16)%32-16; dy=(y-cy+16)%32-16
                    d=math.hypot(dx,dy)+.9*math.sin(math.atan2(dy,dx)*5+cx)
                    if d<r:
                        mid[y][x]=4 if (dx+dy)/r<-.35 and d<r-1 else 3
    else:
        for y in range(32):
            for x in range(32):
                if x%8==4 and y%2==0 or y%8==4 and x%2==0: deep[y][x]=2
        for cx,cy,r,n in((9,9,8,8),(25,24,6.5,6)):
            for y in range(32):
                for x in range(32):
                    dx=(x-cx+16)%32-16; dy=(y-cy+16)%32-16
                    d=math.hypot(dx,dy); a=math.atan2(dy,dx)
                    e=r if math.cos(a*n)>0 else r-2.2
                    if d<e and d>1.6 and not(3<d<r-3.6 and math.cos(a*4)<.35):
                        mid[y][x]=5 if (dx+dy)<-r*.75 else 4 if (dx+dy)<r*.4 else 3
    return deep,mid
def phases(L,boss):
    deep,mid=far_layers(L); out=b''
    for k in range(64):
        if boss: p,q=-k,-(k//2)          # map frozen: layers slide down the screen by themselves
        else: p,q=k,(3*k)//2             # map moves 2px/step: mid falls 1px, deep falls 1/2px
        d=np.roll(deep,-q,0); m=np.roll(mid,-p,0)
        c=np.where(m>=0,m,d)
        for cx in range(4):
            for cy in range(4): out+=tile(c[cy*8:cy*8+8,cx*8:cx*8+8])
    return out

# ---------- terrain (marching-squares over an 8px corner grid) ----------
def tex(L):
    if L>2: return more.tex(L)
    R=random.Random(7+L); t=np.zeros((32,32),int)
    if L==0:
        P=[(R.random()*32,R.random()*32) for _ in range(26)]
        for y in range(32):
            for x in range(32):
                d=sorted((math.hypot(wrapd(x,a),wrapd(y,b)),a,b) for a,b in P)
                e=d[1][0]-d[0][0]; dx=(x-d[0][1]+16)%32-16; dy=(y-d[0][2]+16)%32-16
                t[y][x]=7 if e<.8 else 10 if dx+dy<-2.2 else 8 if dx+dy>1.8 else 9
    elif L==1:
        P=[(R.random()*32,R.random()*32) for _ in range(14)]
        for y in range(32):
            for x in range(32):
                d=sorted((math.hypot(wrapd(x,a),wrapd(y,b)),a,b) for a,b in P)
                e=d[1][0]-d[0][0]; h=int(d[0][1]*7)%3
                dx=(x-d[0][1]+16)%32-16; dy=(y-d[0][2]+16)%32-16
                t[y][x]=6 if e<1 else (9 if e<2.4 and dx+dy<0 else 7+(h>0) if (x+y)%2 or h!=1 else 7)
    else:
        for y in range(32):
            for x in range(32):
                u,v=x%16,y%16; w=8
                if u==0 or v==0: w=9
                if u==15 or v==15: w=6
                if u in(3,12) and v in(3,12): w=10
                if u in(4,13) and v in(4,13): w=6
                if 6<=u<=9 and 3<=v<=12 and (x//16+y//16)%2: w=6 if v%2 else 7
                if (x//16+y//16)%2==0 and 5<=u<=10 and 5<=v<=10: w=7 if (u+v)%3 else 9
                t[y][x]=w
    return t
def edge(L,c,var):   # corners c=(tl,tr,bl,br)
    a=np.zeros((8,8),int); T=tex(L)
    for y in range(8):
        for x in range(8):
            fx,fy=(x+.5)/8,(y+.5)/8
            v=c[0]*(1-fx)*(1-fy)+c[1]*fx*(1-fy)+c[2]*(1-fx)*fy+c[3]*fx*fy
            if L not in more.RECT: v+=.9*fx*(1-fx)*fy*(1-fy)*math.sin(x*2.1+y*1.3+var*2.5)*4*.35
            gy=(c[2]-c[0])*(1-fx)+(c[3]-c[1])*fx; gx=(c[1]-c[0])*(1-fy)+(c[3]-c[2])*fy
            lit=gx+gy>0.1
            if v>=.72: w=T[y+8*var][x+8]
            elif v>=.6: w=(10 if L!=2 else 10) if lit else 7
            elif v>=.48: w=11 if lit else 6
            elif v>=.34: w=0
            else: w=1
            a[y][x]=w
    return a
def ball(a,cx,cy,r,ramp,rim=0):
    H,W=a.shape
    for y in range(H):
        for x in range(W):
            dx,dy=(x+.5-cx)/r,(y+.5-cy)/r; d=dx*dx+dy*dy
            if d<1:
                nz=math.sqrt(1-d); l=max(0,min(.999,(-dx*.55-dy*.6+nz*.6)*.62+.38))
                i=l*(len(ramp)-1)+BAY[y%4][x%4]*.9
                a[y][x]=ramp[min(len(ramp)-1,int(i))]
                if d>1-2.0/r*1.0 and rim is not None and l<.5: a[y][x]=rim
def deco(L,k):       # 16x16 ground ornaments on the terrain texture
    a=tex(L)[:16,:16].copy()
    if L>2: return more.deco(L,k,a)
    if L==0:
        if k==0:
            for i in range(9):
                an=i*2*math.pi/9; ball(a,8+4.6*math.cos(an),8+4.6*math.sin(an),2.7,[7,9,10,11],6)
            ball(a,8,8,2.6,[0,5,5],0)
        else:
            ball(a,5,5,4.6,[3,4,5,11],0); ball(a,11,10,4.6,[3,4,5,11],0); ball(a,4,12,2.8,[3,4,5],0)
    elif L==1:
        ball(a,8,8,7.5,[6,7,8,9,10],0)
        for y in range(16):
            for x in range(16):
                d=math.hypot(x-7.5,y-7.5)
                if d<3.6: a[y][x]=0 if d>2.7 else 2 if d>1.6 or k else 5
        if k:
            for i in range(3,13): a[i][15-i]=5; a[i][16-i]=2
    else:
        for y in range(16):
            for x in range(16):
                dx,dy=x-7.5,y-7.5; d=math.hypot(dx,dy); an=math.atan2(dy,dx)
                e=7.6 if math.cos(an*8+k)>0 else 6.1
                if d<e: a[y][x]=10 if dx+dy<-6 else 9 if dx+dy<1 else 8
                if e<=d<e+1: a[y][x]=0
                if 2.4<d<4.4: a[y][x]=6 if not k else (5 if math.cos(an*3)>0 else 0)
                if d<1.3: a[y][x]=11
    return a

# ---------- bosses: symmetrical, left half 64x64 stored ----------
class Cv:
    def __init__(s,w,h): s.a=np.full((h,w),-1); s.h=np.zeros((h,w))
    def ell(s,cx,cy,rx,ry,ramp,out=0,sq=2.0):
        H,W=s.a.shape
        for y in range(max(0,int(cy-ry-2)),min(H,int(cy+ry+3))):
            for x in range(max(0,int(cx-rx-2)),min(W,int(cx+rx+3))):
                dx,dy=(x+.5-cx)/rx,(y+.5-cy)/ry; d=(abs(dx)**sq+abs(dy)**sq)
                g=1+1.7/min(rx,ry)
                if d<1:
                    nz=math.sqrt(max(0,1-min(1,d))); l=(-dx*.5-dy*.65+nz*.65)*.6+.36
                    i=max(0,l)*(len(ramp)-1)+BAY[y%4][x%4]*.8
                    s.a[y][x]=ramp[max(0,min(len(ramp)-1,int(i)))]
                elif (abs(dx)/g)**sq+(abs(dy)/g)**sq<1 and out is not None: s.a[y][x]=out
    def poly(s,pts,ramp,out=0):
        from PIL import ImageDraw
        H,W=s.a.shape; im=Image.new('L',(W,H)); d=ImageDraw.Draw(im); d.polygon(pts,fill=255); m=np.array(im)>0
        o=np.zeros_like(m)
        for yy in(-1,0,1):
            for xx in(-1,0,1): o|=np.roll(np.roll(m,yy,0),xx,1)
        ys=[p[1] for p in pts]; y0,y1=min(ys),max(ys)
        up=~np.roll(m,1,0)&m; lf=~np.roll(m,1,1)&m
        for y in range(H):
            for x in range(W):
                if m[y][x]:
                    i=(1-(y-y0)/(y1-y0+1))*(len(ramp)-1.6)+BAY[y%4][x%4]*.9
                    s.a[y][x]=ramp[-1] if (up[y][x] or lf[y][x]) else ramp[max(0,min(len(ramp)-1,int(i)))]
                elif o[y][x]: s.a[y][x]=out
def mirror(c):
    a=c.a.copy(); a[:,64:]=a[:,:64][:,::-1]; return a
def boss(L):
    """returns closed full 128x64, open-eye 128x64, wrecked-pods 128x64"""
    res=[]
    for st in range(3):
        c=Cv(128,64); R=[6,7,8,9,10,11]
        if L>2: pod,eye=more.boss_shape(c,L)
        elif L==0:   # REEF WARDEN: armoured crab-fortress
            for k,(x,y) in enumerate(((36,8),(28,16),(24,26))):
                c.poly([(56,y+10),(x+10,y),(x,y+4),(x+6,y+9),(52,y+18)],R[:5])
            c.ell(64,24,42,21,R); c.ell(64,16,30,13,R[1:]); 
            for i in range(4): c.ell(36+i*9,34-(i%2)*2+i,3,3,[9,10,11],7)
            c.poly([(30,30),(22,38),(8,34),(12,24)],R)
            c.ell(16,46,14,15,R); c.poly([(10,44),(14,63),(20,63),(18,50),(24,63),(28,58),(26,42)],R[1:])
            pod=(16,42,6.5); eye=(64,42,14)
        elif L==1: # CINDER MAW: basalt anglerfish
            c.poly([(50,4),(4,14),(18,24),(2,36),(24,38),(50,44)],R[:5])
            c.ell(64,28,38,27,R); 
            for i in range(5): c.poly([(34+i*7,6-i),(38+i*7,18-i),(29+i*7,17-i)],R[2:])
            c.poly([(30,42),(36,58),(64,62),(64,44)],[0,2,2,5],0)
            for i in range(5): c.poly([(31+i*7,42+i//2),(38+i*7,42+i//2),(35+i*7,51+i)],[10,11,11])
            for i in range(4): c.poly([(38+i*7,59),(44+i*7,60),(41+i*7,52)],[10,11,11])
            c.ell(18,40,13,12,R); pod=(18,42,6.5); eye=(64,28,14)
        else:      # THE ESCAPEMENT: rogue tide-clock
            for i in range(24):
                an=i*math.pi/12+.13; c.ell(64+30*math.cos(an),30+27*math.sin(an),4.6,4.6,R[2:],0,4)
            c.ell(64,30,30,27,R); c.ell(64,30,24,21,[0,3,3,4,5],10)
            for i in range(12):
                an=i*math.pi/6; c.ell(64+19*math.cos(an),30+17*math.sin(an),1.6,1.6,[10,11],None)
            c.poly([(38,24),(14,20),(8,30),(38,40)],R); c.ell(16,42,14,14,R,0,3)
            c.poly([(8,54),(12,63),(20,63),(24,54)],R[1:]); pod=(16,42,6.5); eye=(64,32,13)
        x,y,r=pod
        if st==2:
            c.ell(x,y,r+3,r+3,[0,0,6,7],6); c.ell(x-2,y+1,3,3,[13,14],None)
        else:
            c.ell(x,y,r+2,r+2,[6,7,8],0); c.ell(x,y,r,r,[0,13,13,14,15],0)
        x,y,r=eye
        c.ell(x,y,r+2,r*.86+1,R[2:],0)
        if st==0:
            for k in range(-3,4):
                for xx in range(int(x-r+2),int(x+r-2)): c.a[int(y+k*3+(abs(xx+.5-x)*.25))][xx]=6 if k else 0
        else:
            c.ell(x,y,r-1,r*.75,[0,0,12,12],0); c.ell(x,y,r*.66,r*.6,[13,14,14,15],0); c.ell(x,y,r*.22,r*.5,[0,0],None)
            c.a[int(y-4)][int(x-4)]=15; c.a[int(y-4)][int(x-3)]=15
        res.append(mirror(c))
    return [np.where(a<0,1,a) for a in res]

# ---------- sprites ----------
def half(txt,w=8):
    r=[l for l in txt.strip('\n').split('\n')]; a=np.zeros((16,2*w),int)
    for y,l in enumerate(r[:16]):
        l=l.ljust(w,'.')[:w]
        for x,ch in enumerate(l):
            v=0 if ch=='.' else int(ch,16); a[y][x]=v; a[y][2*w-1-x]=v
    return a
MANTA="""
...........1
..........14
.........142
.........147
........1437
........1347
......111447
....1134443f
..113444433f
113444f44f34
1344ff433f34
13ff3211234f
1f21..12244f
11.....1233f
........12a9
.........1b1"""
E1=[# jelly
("""
....1111
..11dddd
.1dddd44
1cdd4ddd
1cddddfd
1ccdddff
.1ccccff
.1711c1c
..161.17
..17.1.6
...16..7
...17..6
..16...1
..17....
...1....
""","""
...11111
.11ddddd
1cddd44d
1cdd4ddd
1ccddddf
11cccdff
..1111c1
..16..17
.16...16
.17..17.
.16..16.
..17..17
..16..1.
...1....
"""),
# dartfin
("""
......11
......12
.1...123
.17..133
.167.137
.1667377
..166667
..156666
...15667
....1569
....1599
.....1b9
.....15b
......15
......15
.......1""","""
......1a
......12
1....123
17...133
167..137
16677377
.1666667
..156666
...15667
....1569
....1599
.....1b9
.....15b
......15
......15
.......1"""),
# urchin
("""
1......1
.d1....d
..d1..1d
...d1111
1..1cccd
.d1ccddd
..1cdd44
..1cd4bb
ddccd4ba
..1cddbb
..1ccddd
.d1cccdd
1..11ccc
...d1111
..d1..1d
.d1....1""","""
.......1
..1....d
..d1...1
...d1111
...1cccd
11.ccddd
.d1cdd44
..1cd499
.1ccd498
dd1cdd99
..1ccddd
...cccdd
..d11ccc
.d1.1111
.1.....d
.......1"""),
# barnacle (ground turret)
("""
.....111
...11333
..133344
.1323344
.1323311
13233218
13233189
13223189
12323189
12232188
12232211
.1223222
.1122222
..112222
....1111
""","""
.....111
...11333
..133344
.1323344
.132331a
1323321b
132331bb
132231b4
123231bb
1223219a
12232211
.1223222
.1122222
..112222
....1111
"""),
# crabot
("""
.11.....
1aa1....
1a1a1...
19a19111
.199abba
..1abbbb
.119ab4b
199aabab
1919a1aa
.1199119
19119999
1.198899
.198.188
.11...11
........""","""
........
11......
aa1.....
1aa1.111
.19aabba
..1abbbb
.119ab4b
199aabab
1919a11a
.1199119
1.119999
.1198899
..19..88
.19...11
.1......"""),
# nautilus gunner
("""
....1111
..115667
.1566777
.1567744
15667711
15671134
15671344
15661344
.1561133
.1556611
1.155566
81.11555
981.1111
.99118b8
..1..181
.......1""","""
....1111
..115667
.1566777
.1567744
15667711
15671134
15671344
15661344
.1561133
.1556611
..155566
.8111555
.981.111
..98118b
...1..18
.......1"""),
# lanternfish weaver
("""
.......1
.....11b
....14bb
...1.1ab
...1..1a
..1.1111
..11eeee
.11eee4e
1e1ee414
1ee1ee1e
.1ee1eee
..1511ee
...15111
....155e
.....1ee
......11""","""
......1b
.....1b4
....11bb
...1.1ab
...1..1a
..1.1111
..11eeee
.11eee4e
.11ee414
1e11ee1e
1ee11eee
.1e511ee
..151111
....155e
....1ee1
.....11."""),
# gear ray
("""
...11...
..1aa1.1
.1199a1a
1a19999a
1999112a
.1911232
..1123f3
1191234f
1a9123ff
.1911232
.1991122
1a998911
1991899a
.1118891
...1891.
....11..""","""
.....11.
.11.1aa1
1aa1199a
1999999a
.199112a
.1911232
119123f3
1a91234f
.19123ff
1191 232
1a991122
.1999911
..11899a
...1889a
...18911
....11..""")]
def enemies(): return [[half(f.strip('\n').replace(' ','1')) for f in e] for e in E1]
def near(px):
    best=min(range(1,16),key=lambda i:sum((px[k]-SPR[i][k]*85)**2*(1.0,1.2,.8)[k] for k in range(3))); return best
def cook(sheet,cx,cy,remap=None):
    im=np.array(Image.open(PACK+sheet+'.png').convert('RGB')).astype(int); bg=im[0:224].reshape(-1,3)
    vals,c=np.unique(bg,axis=0,return_counts=True); key=vals[c.argmax()]
    a=np.zeros((16,16),int); cell=im[cy*14:cy*14+14,cx*12:cx*12+12]
    for y in range(14):
        for x in range(12):
            if abs(cell[y][x]-key).sum()>24:
                n=near(cell[y][x]); a[y+1][x+2]=remap.get(n,n) if remap else n
    return a
def small(txt):
    a=np.zeros((16,8),int)
    for y,l in enumerate(txt.strip('\n').split('\n')[:16]):
        for x,ch in enumerate(l[:8]):
            if ch!='.': a[y][x]=int(ch,16)
    return a
S_NEEDLE=small("""
...44...
..7447..
..7447..
..7447..
..7777..
..7667..
...66...
...66...
...55...""")
S_NEEDLE2=small("""
...44...
..4444..
.744447.
.744447.
.744447.
.774477.
.677776.
..6776..
..6776..
...66...
...66...
...55...""")
S_FAN=small("""
...bb...
..b44b..
.fb44bf.
.ffbbff.
..ffff..
...ff...""")
S_TIDE_=small("""
......77
....7744
..774444
.7447777
74776666
776655..
66......
6.......""")
S_POD=small("""
...11...
..1441..
.134431.
.134f31.
.13ff31.
134ff431
134ff431
133ff331
.123321.
..1221..
...a9...
...b....""")
S_EB1=small("""
..1111..
.1ffff1.
1ff44ff1
1f4444f1
1f4444f1
1ff44ff1
.1ffff1.
..1111..""")
S_EB2=small("""
..1111..
.1eeee1.
1ee44ee1
1e4444e1
1e4444e1
1ee44ee1
.1eeee1.
..1111..""")
S_SPARK=small("""
........
...b....
.b.4.b..
..444...
b44444b.
..444...
.b.4.b..
...b....""")
S_SHIELD=[small("""
.111111.
17777771
17644671
17477471
17477771
17644671
17777471
17477471
17644671
17777771
.111111.""")]
S_PULSE=small("""
.111111.
1ffffff1
1f4444f1
1f4ff4f1
1f4ff4f1
1f4444f1
1f4ffff1
1f4ffff1
1f4ffff1
1ffffff1
.111111.""")
def sprites():
    """returns list of 8x16 arrays and name->index"""
    S=[];N={}
    def add(n,a):
        N[n]=len(S)*2
        for x in range(0,a.shape[1],8): S.append(a[:,x:x+8])
    m=half(MANTA,12); add('MANTA',m)
    def tilt(a):
        b=np.zeros_like(a)
        for y in range(16):
            for x in range(24):
                if x<11:   # near wing folds in
                    sx=int((x-3)*11/8) if x>=3 else -1
                    if sx>=0: b[y][x]=a[y][sx]
                else: b[y][x]=a[max(0,y-(1 if x>17 else 0))][x]
        return b
    l=tilt(m); add('MANTAL',l); add('MANTAR',l[:,::-1])
    for i,cx in enumerate((7,9,11,13,15)): add('BOOM%d'%i,cook('newsh6.shp.000000',cx,6))
    for i in range(4):   # pack bead, reshaded as a pearl
        p=cook('tyrian.shp.01673F',6+i,0); q=np.argwhere(p>0); y0,x0=q.min(0); y1,x1=q.max(0); o=p.copy()
        for y,x in q:
            k=(y-y0)/(y1-y0+1)+(x-x0)/(x1-x0+1)
            o[y][x]=4 if k<.75 else 7 if k<1.15 else 15 if k<1.5 else 13
        add('PEARL%d'%i,o)
    add('NEEDLE',S_NEEDLE);add('NEEDLE2',S_NEEDLE2);add('FAN',S_FAN);add('TIDE',np.hstack([S_TIDE_,S_TIDE_[:,::-1]]))
    add('POD',S_POD);add('EB1',S_EB1);add('EB2',S_EB2);add('CELL',S_SHIELD[0]);add('PULSE',S_PULSE)
    d=np.zeros((16,8),int); d[4:13]=S_NEEDLE[:9][::-1]; add('WAKE',d)
    add('GILL',small("""
........
........
..6666..
.677776.
67444476
.677776.
..6666.."""))
    add('SPINE',small("""
........
...ee...
..e44e..
.e4444e.
.e4444e.
..e44e..
...ee..."""))
    add('LAMP',small("""
...aa...
..abba..
.ab44ba.
.ab44ba.
.ab44ba.
.9abba9.
.99aa99.
..9999..
...99...
...88..."""))
    d=np.zeros((16,8),int); d[3,3]=4; d[4,3]=3; add('STAR',d)
    add('LANCE',small('''
...44...
...44...
...77...
...77...
..7447..
...77...
...77...
...66...
...66...
...55...'''))
    add('DMINE',small('''
...99...
.9.11.9.
..1aa1..
.1abba1.
91ab4a19
91abba19
.1aaaa1.
..1991..
.9.11.9.
...99...'''))
    add('SUN',small('''
...bb...
..b44b..
.b4444b.
.a4444a.
.a4444a.
.a4444a.
.9a44a9.
.9a44a9.
..9aa9..
..9aa9..
...99...
...88...'''))
    add('RELIC',small('''
.111111.
1bbbbbb1
1ba44ab1
1b4444b1
1a4aa4a1
1a4aa4a1
1b4444b1
1ba44ab1
1abbbba1
19aaaa91
.199991.
..1111..'''))
    add('ORB',small('''
........
..1111..
.123321.
12344321
13444321
13443321
12333221
12222221
.122221.
..1111..'''))
    for n,m in(('POD6',{15:11,3:10,2:9}),('POD2',{15:14}),('POD3',{15:10,3:9,2:8}),('POD4',{15:7,3:6,2:5}),('POD5',{15:13,3:13,2:12})):
        p=S_POD.copy()
        for x,y in m.items(): p[S_POD==x]=y
        add(n,p)
    return S,N
# ---------- font ----------
F="""A01110100011000111111100011000110001 B11110100011000111110100011000111110 C01111100001000010000100001000001111 D11110100011000110001100011000111110 E11111100001000011110100001000011111 F11111100001000011110100001000010000 G01111100001000010011100011000101111 H10001100011000111111100011000110001 I11111001000010000100001000010011111 J00111000100001000010000101001001100 K10001100101010011000101001001010001 L10000100001000010000100001000011111 M10001110111010110101100011000110001 N10001110011010110011100011000110001 O01110100011000110001100011000101110 P11110100011000111110100001000010000 Q01110100011000110001101011001001101 R11110100011000111110101001001010001 S01111100001000001110000010000111110 T11111001000010000100001000010000100 U10001100011000110001100011000101110 V10001100011000110001100010101000100 W10001100011000110101101011101110001 X10001100010101000100010101000110001 Y10001100010101000100001000010000100 Z11111000010001000100010001000011111 001110100111010110101101011100101110 100100011000010000100001000010001110 201110100010000100110010001000011111 311110000010000101110000010000111110 400010001100101010010111110001000010 511111100001111000001000011000101110 601110100001000011110100011000101110 711111000010001000100010000100001000 801110100011000101110100011000101110 901110100011000101111000010000101110 .00000000000000000000000000110001100 -00000000000000011111000000000000000 !00100001000010000100001000000000100 '00100001000000000000000000000000000 :00000011000110000000011000110000000 >10000010000010000010001000100010000 +00000001000010011111001000010000000 /00001000010001000100010001000010000 ,00000000000000000000001100010001000 (00010001000100001000010000010000010 )01000001000001000010000100010001000"""
def font():
    g={}
    for t in F.split(' '):
        if len(t)==36: g[t[0]]=t[1:]
    out=[]
    for c in range(32,96):
        a=np.zeros((8,8),int); b=g.get(chr(c))
        if b:
            for y in range(7):
                for x in range(5):
                    if b[y*5+x]=='1': a[y][x+1]=15; a[y][x+2]=15
            for y in range(7,0,-1):
                for x in range(8):
                    if a[y][x]==0 and a[y-1][x]==15 and x<8: a[y][x]=12
        out.append(a)
    return out,g
def logo():
    """BRINEWING wordmark, 256x40, wave-cut letters"""
    g=font()[1]; a=np.full((40,256),-1); W="BRINEWING"; x0=11
    for i,ch in enumerate(W):
        b=g[ch]
        for y in range(35):
            for x in range(23):
                gx=min(4,int(x/4.6)); gy=y//5
                on=b[gy*5+gx]=='1'
                if on:
                    X=x0+i*26+x+(34-y)//9; Y=y+2
                    a[Y][X]=11 if y<9 else 10 if y<14 else 9 if y<20 else 8 if y<27 else 7
    m=a>=0
    wave=lambda x:21+int(2.2*math.sin(x/9))
    for y in range(40):
        for x in range(256):
            if m[y][x] and abs(y-wave(x))<1: a[y][x]=15
            if m[y][x] and y>wave(x): a[y][x]={9:5,8:4,7:4,10:5}.get(a[y][x],a[y][x])
    o=np.zeros_like(m)
    for yy in(-1,0,1,2):
        for xx in(-1,0,1,2): o|=np.roll(np.roll(m,yy,0),xx,1)
    a[o&~m]=0
    return a

import more
for _k,_v in more.PAL.items():
    while len(BGP)<=_k: BGP.append(None)
    BGP[_k]=_v

def mid(k):
    """32x32 mid-bosses in the sprite palette"""
    c=Cv(32,32); M=[2,2,3,3,4]; T_=[5,5,6,6,7]; P=[12,12,13,13,15,4]; O=[8,9,9,10,11]; G=[5,14,14,4]
    if k==0:    # hermit tank
        for x in(5,27): c.ell(x,20,4,7,O,1)
        c.ell(16,13,12,11,[8,9,10,11],1); c.ell(16,12,7,6,[9,10,11,4],1); c.ell(16,23,6,5,M,1)
    elif k==1:  # ember wasp
        for m in(-1,1): c.poly([(16,10),(16+m*14,3),(16+m*15,14),(16+m*5,20)],[9,10,11],1)
        c.ell(16,15,6,12,[8,8,9,10],1); c.ell(16,8,5,5,M,1)
        for y in(15,20,24): c.a[y,12:20]=1
    elif k==2:  # shard star
        for a in range(6): 
            t=a*math.pi/3+.52; c.poly([(16+5*math.cos(t+.9),16+5*math.sin(t+.9)),(16+15*math.cos(t),16+15*math.sin(t)),(16+5*math.cos(t-.9),16+5*math.sin(t-.9))],[6,7,4],1)
        c.ell(16,16,7,7,T_+[4],1)
    elif k==3:  # wreck crane
        c.poly([(3,6),(29,6),(26,20),(6,20)],M,1); c.poly([(5,20),(3,30),(10,24)],[8,9],1); c.poly([(27,20),(29,30),(22,24)],[8,9],1); c.ell(16,13,6,6,O,1)
    elif k==4:  # pollen moth
        for m in(-1,1): c.ell(16+m*9,10,7,8,P,1); c.ell(16+m*7,22,6,6,[12,13,15],1); c.ell(16+m*9,10,2.5,2.5,[14,14,4],None)
        c.ell(16,16,4,12,G,1)
    elif k==5:  # clock beetle
        for a in range(10): t=a*math.pi/5; c.ell(16+12*math.cos(t),16+12*math.sin(t),3.4,3.4,[9,10],1)
        c.ell(16,16,12,12,[8,9,10,11],1); c.ell(16,16,7,7,[12,13],1); c.poly([(15,8),(17,8),(17,17),(22,20),(15,18)],[4,4],1)
    else:       # vein drone
        for m in(-1,1): c.poly([(16,6),(16+m*13,2),(16+m*15,18),(16+m*8,30),(16+m*5,18)],[8,12,15],1)
        c.ell(16,15,8,11,[8,9,15,4],1)
    if k in(0,3,6): c.ell(16,15,3,3,[14,4],1)
    if k==0: c.a[c.a==-1]=0
    a=c.a.copy(); a[0]=np.where(a[0]==1,0,a[0]); a[a<0]=0; return a
def fireball():
    a=np.zeros((32,32),int); R=random.Random(5)
    P=[(16+R.uniform(-8,8),16+R.uniform(-8,8),R.uniform(4,8)) for _ in range(11)]
    for y in range(32):
        for x in range(32):
            v=max(1-math.hypot(x+.5-p,y+.5-q)/r for p,q,r in P)+BAY[y%4][x%4]*.16
            a[y][x]=0 if v<.04 else 8 if v<.2 else 9 if v<.38 else 10 if v<.55 else 11 if v<.74 else 4
    return a
def wall():       # spiked hazard block, warning colours shared by every sea (HUD palette)
    a=np.zeros((16,16),int)
    for y in range(16):
        for x in range(16):
            d=abs(x-7.5)+abs(y-7.5)
            a[y][x]=0 if d>13 else 13 if d>10.4 else 14 if ((x+y)//3)%2 and d>5 else 0 if d>5 else 15 if d<2.4 else 13
    return a
def cache(L):     # cracked ground: something is under it
    a=tex(L)[:16,:16].copy()
    for y in range(16):
        for x in range(16):
            d=math.hypot(x-7.5,y-7.5)
            if d<7.3: a[y][x]=6 if d>6 else 8
            if d<5 and (abs(x-7.5-1.5*math.sin(y))<.8 or abs(y-7.5-1.5*math.sin(x*1.3))<.8): a[y][x]=0
            if d<1.8: a[y][x]=14
    return a
