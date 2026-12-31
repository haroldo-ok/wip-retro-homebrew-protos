"""Original pixel art for NEWT VOLTAGE, drawn with primitives."""
import math
from PIL import Image, ImageDraw
def rgb(r,g,b): return (r,g,b)
SPAL=[(0,0,0),(0,0,1),(3,3,3),(3,2,0),(2,1,0),(3,3,0),(2,2,0),(0,2,1),(0,1,1),(1,3,3),(2,1,3),(1,0,2),(2,2,2),(1,1,1),(3,0,0),(1,1,3)]
# 5/6 are Pim's shell: they change with the selected weapon, so nothing else uses them
T,K,W,AM,RU,Y,YD,G,GD,CY,PU,PD,LG,DG,R,BL=range(16)
def new(w,h): 
    i=Image.new('P',(w,h),0); return i,ImageDraw.Draw(i)
def ell(d,cx,cy,rx,ry,c): d.ellipse([cx-rx,cy-ry,cx+rx,cy+ry],fill=c)
def outline(im,c=K):
    w,h=im.size;p=im.load();o=im.copy();q=o.load()
    for y in range(h):
        for x in range(w):
            if p[x,y]==0 and any(0<=x+a<w and 0<=y+b<h and p[x+a,y+b] not in(0,) for a,b in((1,0),(-1,0),(0,1),(0,-1))): q[x,y]=c
    return o
def flip(im): return im.transpose(Image.FLIP_LEFT_RIGHT)


# ---- Pim, a mechanical newt: 24x32, faces right, feet at y=31 ----
def pim(leg=0,bob=0,air=0,dash=0,cling=0,hurt=0,shoot=0,blink=0):
    im,d=new(24,32); b=bob
    def skull(x,y):      # flat wedge skull, one big lens, side bolt, whip aerial
        d.rectangle([x,y+1,x+9,y+9],fill=Y); d.line([(x+1,y),(x+8,y)],fill=Y)
        d.polygon([(x+9,y+3),(x+14,y+6),(x+14,y+9),(x+9,y+9)],fill=Y)
        d.line([(x+1,y+10),(x+13,y+10)],fill=YD); d.line([(x+4,y+8),(x+14,y+8)],fill=K)
        ell(d,x+7,y+4,3,3,DG); ell(d,x+7,y+4,2,2,R if hurt else CY)
        if blink: d.line([(x+5,y+4),(x+9,y+4)],fill=K)
        else: d.point([(x+7,y+3),(x+8,y+3)],fill=W)
        ell(d,x+1.5,y+5,1.5,1.5,LG); d.line([(x+1,y),(x-1,y-3)],fill=LG); d.point([(x-1,y-4),(x-2,y-4)],fill=R)
        if shoot: d.rectangle([x+12,y+7,x+14,y+9],fill=CY); d.point([(x+14,y+8)],fill=W)
    def cable(pts):      # segmented tail, two-prong plug
        d.line(pts,fill=LG,width=2)
        for q in pts[1:-1]: d.point([q],fill=DG)
        x,y=pts[-1]; d.rectangle([x-1,y-2,x+1,y],fill=DG); d.line([(x-1,y-4),(x-1,y-3)],fill=CY); d.line([(x+1,y-4),(x+1,y-3)],fill=CY)
    if dash:
        cable([(8,26),(4,27),(2,24)])
        d.rectangle([5,23,15,28],fill=Y); d.line([(5,28),(15,28)],fill=YD); d.line([(9,23),(9,28)],fill=YD); d.line([(12,23),(12,28)],fill=YD)
        for x in(5,13): d.rectangle([x,29,x+5,30],fill=DG); d.point([(x+1,29),(x+4,29)],fill=LG)
        skull(9,18); return outline(im)
    tw={0:0,1:1,2:0,3:-1}[leg%4]
    cable([(8,25),(4,28),(2,27)] if cling else [(8,24+b),(4,26+b+tw),(2,22+b+tw)])
    def leg_(x,y): 
        d.line([(10,25+b),(x+1,y-3)],fill=LG,width=2); d.rectangle([x,y-2,x+4,y],fill=G); d.line([(x,y),(x+4,y)],fill=GD); d.point([(x+1,y-3)],fill=DG)
    L=[((6,30),(12,30)),((3,29),(14,30)),((8,30),(10,28)),((13,30),(4,28))][leg%4] if leg<4 else [((5,30),(12,27)),((11,30),(7,27))][leg-4]
    if air==1: L=((5,30),(13,28))
    if air==2: L=((4,28),(13,30))
    if cling: L=((13,30),(13,26))
    leg_(*L[0]); leg_(*L[1])
    d.rectangle([8,15+b,15,25+b],fill=Y); d.rectangle([7,17+b,16,23+b],fill=Y)      # barrel chest
    d.line([(8,25+b),(15,25+b)],fill=YD); d.line([(7,21+b),(16,21+b)],fill=YD); d.line([(7,17+b),(7,23+b)],fill=YD)
    d.rectangle([12,17+b,14,19+b],fill=K); d.point([(13,18+b)],fill=CY)
    if air==1: A=[(10,18+b),(17,16+b)]
    elif cling: A=[(11,18),(20,16)]
    elif air==2: A=[(9,18),(4,16)]
    elif shoot: A=[(10,19+b),(17,20+b)]
    else: A=[(10,18+b),([10,6,11,14,8,12][leg],23+b)]
    d.line(A,fill=LG,width=2); x,y=A[1]; d.rectangle([x-1,y-1,x+1,y+1],fill=G)
    skull(7,4+b); return outline(im)
HERO=[pim(),pim(blink=1),pim(1),pim(2,-1),pim(3),pim(2,0),pim(air=1),pim(air=2),pim(dash=1),pim(cling=1),pim(air=2,hurt=1),
      pim(shoot=1),pim(air=1,shoot=1),pim(1,shoot=1),pim(3,shoot=1),pim(4,-1),pim(5,-1),pim(2,-1,shoot=1),pim(4,-1,shoot=1)]
# ---- enemy machines ----
def beetle(f):
    im,d=new(16,16)
    d.pieslice([2,4,14,20],180,360,fill=PU); d.line([(8,4),(8,11)],fill=PD); d.arc([2,4,14,20],270,360,fill=PD)
    d.rectangle([1,9,4,12],fill=LG); d.point([(2,10)],fill=R); d.point([(5,6),(6,5)],fill=W)
    d.rectangle([8,1,9,3],fill=AM); d.rectangle([6 if f else 7,0,11 if f else 10,1],fill=AM)
    for x in((4,8,12) if f else (3,7,11)): d.line([(x,12),(x-1,14)],fill=DG)
    d.line([(3,12),(13,12)],fill=DG); return outline(im)
def moth(f):      # rotor drone
    im,d=new(16,16)
    if f: d.line([(0,3),(6,3)],fill=LG); d.line([(9,3),(15,3)],fill=LG)
    else: d.line([(2,3),(4,3)],fill=W); d.line([(11,3),(13,3)],fill=W)
    d.line([(3,4),(3,6)],fill=DG); d.line([(12,4),(12,6)],fill=DG); d.rectangle([2,7,13,10],fill=AM); d.line([(2,10),(13,10)],fill=RU)
    d.rectangle([5,6,10,13],fill=LG); d.rectangle([6,8,9,11],fill=K); d.rectangle([7,9,8,10],fill=R); return outline(im)
def pod(f):       # shutter turret
    im,d=new(16,16); d.rectangle([2,13,13,14],fill=DG)
    if f:
        d.rectangle([3,9,12,12],fill=G); d.rectangle([5,4,10,8],fill=LG); d.rectangle([1,5,4,7],fill=DG); d.rectangle([11,5,14,7],fill=DG); d.rectangle([6,5,9,7],fill=R); d.point([(6,5)],fill=W)
    else:
        d.pieslice([1,5,14,21],180,360,fill=G); 
        for x in(4,7,11): d.line([(x,7),(x,12)],fill=GD)
        d.line([(3,9),(12,9)],fill=W); d.line([(3,10),(12,10)],fill=GD)
    return outline(im)
def hopper(f):
    im,d=new(16,16); y=0 if f else 4
    d.rectangle([3,1+y,12,7+y],fill=CY); d.line([(3,7+y),(12,7+y)],fill=BL); d.rectangle([5,3+y,10,5+y],fill=K); d.point([(6,4+y),(9,4+y)],fill=W)
    d.rectangle([1,3+y,2,5+y],fill=LG); d.rectangle([13,3+y,14,5+y],fill=LG); d.point([(7,0+y)],fill=R)
    for i,yy in enumerate(range(9+y,14,2 if f else 1)): d.line([(5,yy),(10,yy+(1 if f else 0))],fill=LG if i%2==0 else DG)
    d.line([(4,14),(11,14)],fill=DG); return outline(im)
def vent(f):
    im,d=new(16,32)
    for y in range(32):
        w=2+(y*5)//40+int(1.6*math.sin(y*.9+f*3))
        d.line([(8-w-1,y),(7+w+1,y)],fill=PU); d.line([(8-w+1,y),(7+w-1,y)],fill=CY)
        if w>2: d.line([(8-w+3,y),(7+w-3,y)],fill=W)
    return im
def roller(f):
    im,d=new(16,16); ell(d,7.5,7.5,6.5,6.5,DG); ell(d,7.5,7.5,4.5,4.5,AM); ell(d,7.5,7.5,2,2,K); d.rectangle([7,7,8,8],fill=R)
    if f: 
        for q in((7,2),(7,12),(2,7),(12,7)): d.rectangle([q[0],q[1],q[0]+1,q[1]+1],fill=W)
    else: 
        for q in((3,3),(11,3),(3,11),(11,11)): d.rectangle([q[0],q[1],q[0]+1,q[1]+1],fill=W)
    return outline(im)
def crusher():
    im,d=new(16,16); d.rectangle([5,0,10,5],fill=DG); d.line([(6,0),(6,5)],fill=LG); d.rectangle([1,6,14,11],fill=LG); d.line([(1,6),(14,6)],fill=W)
    d.rectangle([4,8,5,9],fill=R); d.rectangle([10,8,11,9],fill=R)
    for x in range(1,14,4): d.polygon([(x,12),(x+3,12),(x+1,15)],fill=AM)
    return outline(im)
def shield(f):    # riot door on tank treads, faces left
    im,d=new(16,16); d.rectangle([5,3,12,10],fill=BL); d.rectangle([6,0,11,3],fill=LG); d.rectangle([6,1,8,2],fill=R); d.line([(12,4),(12,10)],fill=PD)
    d.rectangle([4,11,14,14],fill=DG)
    for x in(5,8,11): d.point([(x+f,12),(x+f,13)],fill=LG)
    d.rectangle([1,2,3,12],fill=AM); d.line([(1,2),(1,12)],fill=W); d.point([(2,5),(2,9)],fill=RU); return outline(im)
def gunner(f):
    im,d=new(16,16); ell(d,7.5,7,5,5,BL); d.arc([2,2,13,12],0,120,fill=PD); d.rectangle([4,6,11,8],fill=K); d.rectangle([6 if f else 8,6,7 if f else 9,8],fill=R)
    d.rectangle([6,12,9,14],fill=LG); d.line([(1,4 if f else 9),(1,7 if f else 11)],fill=LG); d.line([(14,4 if f else 9),(14,7 if f else 11)],fill=LG); d.point([(5,4),(6,3)],fill=W); return outline(im)
# ---- shots / fx ----
def small(): im,d=new(8,16); ell(d,3.5,7.5,3,2,CY); d.rectangle([2,7,5,8],fill=W); return im
def mid(): im,d=new(16,16); ell(d,8,7.5,6,4,PU); ell(d,9,7.5,4.5,2.6,CY); ell(d,10,7.5,2,1,W); return im
def big(f):
    im,d=new(16,16)
    d.polygon([(0,8),(6,1),(9,0),(15,7),(9,15),(6,14)] if f else [(1,4),(8,1),(14,3),(15,9),(8,14),(0,12)],fill=PU)
    ell(d,8,7.5,5.5,5,CY); d.line([(10,3),(6,7),(10,8),(6,12)],fill=W,width=2); return im
def seed(): im,d=new(8,16); ell(d,3.5,7.5,2.5,2.5,R); d.point([(2,6),(3,6)],fill=W); return outline(im)
def saw(f):
    im,d=new(16,16)
    for k in range(6):
        a=k*1.047+f*.52; d.polygon([(7.5+7*math.cos(a),7.5+7*math.sin(a)),(7.5+5*math.cos(a+.7),7.5+5*math.sin(a+.7)),(7.5+4*math.cos(a-.5),7.5+4*math.sin(a-.5))],fill=LG)
    ell(d,7.5,7.5,4.5,4.5,LG); ell(d,7.5,7.5,2,2,R); d.point([(5,4),(6,4)],fill=W); return im
def frost():
    im,d=new(16,16)
    for q in(((8,1),(8,14)),((2,4),(13,11)),((2,11),(13,4))): d.line(q,fill=CY,width=1)
    ell(d,7.5,7.5,3,3,W); return im
def anchor():
    im,d=new(16,16); d.line([(7,3),(7,12)],fill=LG,width=2); d.arc([2,3,13,14],20,160,fill=LG,width=2); d.line([(5,5),(10,5)],fill=LG,width=2); ell(d,7.5,2,1.5,1.5,AM); return outline(im)
def pulse():
    im,d=new(16,16); ell(d,7.5,7.5,5,5,G); ell(d,7.5,7.5,3,3,W); ell(d,7.5,7.5,1.5,1.5,G); return im
def beam(): im,d=new(16,16); d.rectangle([0,5,15,9],fill=PU); d.rectangle([0,6,15,8],fill=W); return im
def nut():
    im,d=new(16,16); d.polygon([(4,3),(11,3),(14,7),(11,12),(4,12),(1,7)],fill=AM); d.line([(4,12),(11,12)],fill=RU); ell(d,7.5,7.5,2.5,2.5,K); return outline(im)
def swirl(): im,d=new(16,16); d.arc([1,3,12,12],200,60,fill=W,width=2); d.arc([4,5,15,13],20,230,fill=LG,width=2); return im
def flame(f):
    im,d=new(16,16); d.polygon([(2,15),(4 if f else 2,7),(6,10),(8,1 if f else 3),(10,9),(13 if f else 12,6),(13,15)],fill=R)
    d.polygon([(4,15),(6,11),(8,6),(10,11),(11,15)],fill=AM); d.polygon([(6,15),(8,11),(9,15)],fill=W); return im
def boom(f):
    im,d=new(16,16)
    if f==0: ell(d,7.5,7.5,4,4,AM); ell(d,7.5,7.5,2,2,W)
    elif f==1: ell(d,7.5,7.5,7,7,R); ell(d,7.5,7.5,5,5,AM); ell(d,8,8,3,3,W)
    else:
        for a in range(8):
            x=7.5+6*math.cos(a*.785);y=7.5+6*math.sin(a*.785); d.rectangle([x-1,y-1,x+1,y],fill=LG if a%2 else R)
    return im
def battery(c):
    im,d=new(16,16); d.rectangle([6,2,9,3],fill=LG); d.rectangle([3,4,12,14],fill=LG); d.rectangle([4,6,11,12],fill=c); d.line([(8,6),(6,9),(9,9),(7,12)],fill=W); return outline(im)
def mote(f):
    im,d=new(8,16)
    if f: d.line([(3,5),(3,9)],fill=CY); d.line([(1,7),(5,7)],fill=CY); d.point([(3,7)],fill=W)
    else: d.rectangle([3,7,4,8],fill=W)
    return im
def puff(): im,d=new(8,16); ell(d,3,12,2.5,2.5,LG); ell(d,4,11,1,1,W); return im
# ---- bosses 32x32: idle, alt, attack ----
def eyes(d,y,a,b,c,w=4,h=3):
    for x in(a,b): d.rectangle([x,y,x+w,y+h],fill=K); d.rectangle([x+1,y+1,x+w-1,y+h-1],fill=c)
def feet(d,f,c=DG,a=6,b=20):
    for x,o in((a,f==1),(b,f==0)): d.rectangle([x,28-o,x+5,30],fill=c); d.line([(x,30),(x+5,30)],fill=LG)
def harrow(f):    # field harvester: thresher drum face, sickle arms
    im,d=new(32,32); feet(d,f,GD); d.rectangle([7,9,24,27],fill=G); d.line([(7,27),(24,27)],fill=GD); d.rectangle([9,2,22,9],fill=G); eyes(d,4,10,17,AM)
    d.rectangle([9,13,22,22],fill=DG)
    for i,y in enumerate(range(13,23,3)): d.line([(9,y+(f==1)),(22,y+(f==1))],fill=LG); [d.point([(x+(i%2)*2,y+1)],fill=W) for x in range(10,22,4)]
    s=[14,16,8][f]
    for m in(0,1):
        q=lambda x:31-x if m else x
        d.line([(q(7),13),(q(3),s)],fill=AM,width=2); d.arc([q(5)-4,s-6,q(5)+4,s+4] if not m else [q(5)-4,s-6,q(5)+4,s+4],150 if not m else 270,270 if not m else 30,fill=W,width=2)
    d.rectangle([14,0,17,2],fill=AM); return outline(im)
def boiler(f):    # pressure tank with a grate mouth
    im,d=new(32,32); y=f==1; feet(d,2,RU,5,21); ell(d,15.5,15+y,12.5,11.5,RU); d.arc([4,4+y,27,26+y],0,100,fill=R)
    d.rectangle([13,0+y,18,4+y],fill=DG); d.rectangle([11,0+y,20,1+y],fill=LG); eyes(d,8+y,8,19,R if f==2 else AM)
    d.rectangle([9,15+y,22,22+y],fill=K); d.rectangle([10,16+y,21,21+y],fill=R if f==2 else AM)
    for x in(12,15,18): d.line([(x,15+y),(x,22+y)],fill=DG)
    for x in(4,27): d.point([(x,13+y),(x,18+y)],fill=LG)
    d.rectangle([0,13+y,3,20+y],fill=DG); d.rectangle([28,13+y,31,20+y],fill=DG); return outline(im)
def vane(f):      # weather mast with turbine arms
    im,d=new(32,32); a0=[0,.5,1.0][f]
    for k in range(4):
        a=a0+k*1.5708+.4; x=15.5+14*math.cos(a); y=13+12*math.sin(a); n=a+1.57
        d.polygon([(15.5,13),(x+3*math.cos(n),y+3*math.sin(n)),(x-1*math.cos(n),y-1*math.sin(n))],fill=LG if k%2 else W)
    ell(d,15.5,13,7,7,BL); d.arc([9,6,22,20],20,160,fill=PD); eyes(d,10,10,17,R if f==2 else CY); d.rectangle([13,16,18,17],fill=K)
    d.polygon([(12,20),(19,20),(17,29),(14,29)],fill=DG); d.line([(15,20),(15,29)],fill=LG); d.polygon([(10,30),(15,27),(21,30)],fill=AM); return outline(im)
def chiller(f):   # walking freezer
    im,d=new(32,32); y=f==1; feet(d,f,BL); d.rectangle([5,2+y,26,27],fill=W); d.rectangle([24,2+y,26,27],fill=CY); d.line([(5,27),(26,27)],fill=BL)
    d.line([(5,13+y),(26,13+y)],fill=BL); d.rectangle([7,15+y,8,20+y],fill=LG); eyes(d,5+y,8,17,R if f==2 else BL,5,4)
    if f==2: d.rectangle([11,16,22,24],fill=K); d.rectangle([12,17,21,23],fill=CY); [d.polygon([(x,17),(x+2,17),(x+1,20)],fill=W) for x in(12,16,19)]
    else: d.rectangle([13,17+y,20,23+y],fill=CY); d.line([(13,20+y),(20,20+y)],fill=BL)
    for x in(6,11,20): d.polygon([(x,27),(x+3,27),(x+1,30)],fill=CY)
    d.rectangle([1,11+y,4,18+y],fill=CY); d.rectangle([27,11+y,30,18+y],fill=CY); return outline(im)
def dredge(f):    # harbour crane, clamshell claws
    im,d=new(32,32); d.rectangle([5,26,26,30],fill=DG)
    for x in range(6,26,4): d.rectangle([x+(f==1),28,x+1+(f==1),29],fill=LG)
    d.rectangle([9,13,22,26],fill=AM); d.line([(9,26),(22,26)],fill=RU); d.rectangle([11,4,20,13],fill=RU); eyes(d,6,11,16,CY,4,4)
    for x in range(10,22,4): d.polygon([(x,16),(x+2,16),(x,19),(x-1,19)],fill=K)
    h=[14,12,3][f]
    for m in(0,1):
        q=lambda x:31-x if m else x
        d.line([(q(9),16),(q(4),h+4)],fill=LG,width=2); d.polygon([(q(4),h+4),(q(0),h),(q(1),h-3)],fill=LG); d.polygon([(q(4),h+4),(q(8),h),(q(7),h-3)],fill=LG); ell(d,q(4),h+4,1.5,1.5,DG)
    return outline(im)
def signal(f):    # railway signal robot
    im,d=new(32,32); feet(d,f,DG,8,18); d.rectangle([11,20,20,28],fill=LG); d.line([(15,20),(15,28)],fill=DG)
    d.rectangle([8,1,23,20],fill=DG); d.rectangle([9,2,22,19],fill=PD)
    for i,(y,c) in enumerate(((2,R),(8,AM),(14,G))):
        on=(i==0 and f==2) or (i==1 and f==1) or (i==2 and f==0); ell(d,15.5,y+2.5,2.8,2.5,c if on else K); 
        if on: d.point([(14,y+1),(15,y+1)],fill=W)
    s=[18,16,6][f]
    d.line([(8,12),(3,s)],fill=LG,width=2); d.rectangle([0,s-3,5,s+1],fill=R); d.line([(0,s-1),(5,s-1)],fill=W)
    d.line([(23,12),(28,s)],fill=LG,width=2); d.rectangle([26,s-3,31,s+1],fill=R); d.line([(26,s-1),(31,s-1)],fill=W); return outline(im)
def prism(f):     # projector on a tripod, crystal crown
    im,d=new(32,32)
    for x in(6,15,25): d.line([(15,20),(x,30)],fill=LG,width=2)
    d.rectangle([6,9,25,21],fill=PU); d.line([(6,21),(25,21)],fill=PD); d.line([(25,9),(25,21)],fill=PD)
    ell(d,15.5,15,6,5.5,K); ell(d,15.5,15,4.5,4.2,[CY,PU,W][f]); ell(d,14,13.5,1,1,W)
    for x,h,c in((7,3,CY),(13,0,W),(20,3,CY)): d.polygon([(x,8),(x+2,h),(x+4,8)],fill=c)
    ell(d,3.5,14,3,3,DG); ell(d,27.5,14,3,3,DG); d.point([(3+f,13),(27+f,13)],fill=LG); return outline(im)
def magna(f):     # scrapyard magnet
    im,d=new(32,32); feet(d,f,DG); d.rectangle([8,16,23,28],fill=BL); d.line([(8,28),(23,28)],fill=PD); d.rectangle([12,19,19,24],fill=K); d.rectangle([13,20,18,23],fill=CY if f!=2 else R)
    d.arc([3,1,28,27],180,360,fill=R,width=6); d.rectangle([3,13,8,18],fill=R); d.rectangle([23,13,28,18],fill=R); d.rectangle([3,17,8,20],fill=W); d.rectangle([23,17,28,20],fill=W)
    d.rectangle([10,8,21,15],fill=LG); eyes(d,10,10,17,AM)
    if f==2: [d.line([(x,22),(x+2,25)],fill=CY) for x in(2,5,25,28)]
    return outline(im)
def crasher(f):   # street barrier truck
    im,d=new(32,32); 
    for x in(4,21): ell(d,x+3,27,4,3.6,DG); ell(d,x+3,27,1.5,1.5,LG)
    d.rectangle([4,9,27,25],fill=LG); d.line([(4,25),(27,25)],fill=DG); d.rectangle([7,3,24,10],fill=DG); eyes(d,5,8,18,R if f==2 else CY)
    d.rectangle([2,16,29,21],fill=W)
    for x in range(2,28,6): d.polygon([(x+3,16),(x+6,16),(x+3,21),(x,21)],fill=R)
    d.rectangle([13,0,18,3],fill=R if f==1 else AM); return outline(im)
def sentinel(f):  # spire gate eye
    im,d=new(32,32); d.polygon([(15,0),(30,11),(26,29),(5,29),(1,11)],fill=DG); d.polygon([(15,3),(27,12),(24,26),(7,26),(4,12)],fill=LG)
    ell(d,15.5,15,8,7,W); ell(d,15.5+[0,2,0][f],15,4,5,R); ell(d,15.5+[0,2,0][f],15,1.5,3,K)
    if f==2: d.pieslice([7,8,24,22],180,360,fill=DG); d.line([(8,15),(23,15)],fill=R)
    for x in(4,25): d.rectangle([x,23,x+2,30],fill=AM)
    return outline(im)
def lathe(f):     # assembly-line arm crab
    im,d=new(32,32); ell(d,15.5,17,9,7,AM); d.arc([7,11,24,24],10,170,fill=RU); eyes(d,13,9,18,G)
    for m in(0,1):
        q=lambda x:31-x if m else x
        d.line([(q(8),20),(q(3),24),(q(2),30)],fill=LG,width=2); d.line([(q(10),23),(q(8),30)],fill=LG,width=2)
        h=[6,8,2][f]; d.line([(q(9),13),(q(4),h+4)],fill=DG,width=2); ell(d,q(4),h+2,4,4,LG); ell(d,q(4),h+2,1.5,1.5,R)
        [d.point([(q(4)+int(4.6*math.cos(k*1.05+f)),h+2+int(4.6*math.sin(k*1.05+f)))],fill=W) for k in range(6)]
    d.rectangle([13,19,18,21],fill=K); return outline(im)
def governor(f):  # centrifugal regulator in a bell coat
    im,d=new(32,32); d.polygon([(11,13),(20,13),(27,30),(4,30)],fill=PD); d.polygon([(14,13),(17,13),(19,30),(12,30)],fill=PU); [d.point([(15,y)],fill=AM) for y in(16,20,24)]
    ell(d,15.5,8,6,6,W); d.arc([9,2,22,14],0,120,fill=LG); d.rectangle([10,7,21,9],fill=K); d.rectangle([[12,16,14][f],7,[14,18,17][f],9],fill=R)
    s=[13,10,6][f]; 
    for x in(3,28): d.line([(15,2),(x,s)],fill=LG); ell(d,x,s+1,3,3,AM); d.point([(x-1,s)],fill=W)
    d.line([(4,30),(27,30)],fill=AM); return outline(im)
def core(f):      # what was inside
    im,d=new(32,32)
    for k in range(8):
        a=k*.785+f*.26; x=15.5+14*math.cos(a);y=15.5+14*math.sin(a); d.line([(15.5,15.5),(x,y)],fill=LG if k%2 else AM,width=3)
    ell(d,15.5,15.5,10,10,PD); ell(d,15.5,15.5,8,8,PU); ell(d,15.5,15.5,5.5,5.5,K); ell(d,15.5,15.5,[4,3,5][f],[4,3,5][f],R); ell(d,14,14,1.5,1.5,W); return outline(im)
def alert(): im,d=new(8,16); d.rectangle([2,2,5,9],fill=R); d.rectangle([3,2,4,8],fill=W); d.rectangle([2,11,5,13],fill=R); return outline(im)
def icicle(): im,d=new(8,16); d.polygon([(0,0),(7,0),(4,15),(3,15)],fill=CY); d.line([(2,1),(3,10)],fill=W); return im
def car():      # one metro carriage
    im,d=new(16,16); d.rectangle([0,2,15,12],fill=LG); d.line([(0,2),(15,2)],fill=W); d.rectangle([2,4,6,8],fill=CY); d.rectangle([9,4,13,8],fill=CY); d.rectangle([0,10,15,11],fill=R); d.rectangle([2,13,5,14],fill=DG); d.rectangle([10,13,13,14],fill=DG); return outline(im)
def plate():    # hidden armour plate
    im,d=new(16,16); d.polygon([(7,1),(13,4),(12,10),(7,14),(2,10),(1,4)],fill=AM); d.polygon([(7,3),(11,5),(10,9),(7,12),(4,9),(3,5)],fill=W); d.line([(7,5),(7,9)],fill=G); d.line([(5,7),(9,7)],fill=G); return outline(im)
# ---- mini-bosses
def drum(f):
    im,d=new(32,32); feet(d,f); d.rectangle([6,6,25,27],fill=PD); d.ellipse([6,2,25,10],fill=PU); d.ellipse([9,4,22,8],fill=K)
    for y in(13,24): d.line([(6,y),(25,y)],fill=AM)
    eyes(d,15,9,18,R if f==2 else W); d.rectangle([13,20,18,22],fill=K); s=[18,14,8][f]
    for x in(2,26): d.rectangle([x,s,x+3,s+8],fill=LG); d.rectangle([x-1,s-3,x+4,s],fill=AM)
    return outline(im)
def rotor(f):
    im,d=new(32,32); w=[14,9,12][f]
    d.line([(15-w,4),(16+w,4)],fill=W,width=2); d.rectangle([14,4,17,9],fill=DG); ell(d,15.5,16,9,8,G); d.arc([7,8,24,24],0,110,fill=GD); eyes(d,13,9,18,R if f==2 else AM)
    d.rectangle([11,23,20,26],fill=DG); d.polygon([(12,27),(19,27),(16,31)],fill=LG); d.rectangle([1,14,6,18],fill=LG); d.rectangle([25,14,30,18],fill=LG); return outline(im)
def press(f):
    im,d=new(32,32); y=[0,2,5][f]; d.rectangle([3,26,28,30],fill=DG); d.rectangle([5,4,8,26],fill=LG); d.rectangle([23,4,26,26],fill=LG); d.rectangle([4,0,27,4],fill=DG)
    d.rectangle([9,6+y,22,17+y],fill=AM); d.line([(9,17+y),(22,17+y)],fill=RU); eyes(d,8+y,10,17,K if f==1 else R); [d.polygon([(x,18+y),(x+3,18+y),(x+1,21+y)],fill=W) for x in(10,14,18)]; return outline(im)
def lamp(f):
    im,d=new(32,32)
    for m in(0,1):
        q=lambda x:31-x if m else x
        d.line([(q(12),18),(q(4),14+f),(q(1),30)],fill=LG,width=2); d.line([(q(13),20),(q(8),22+f),(q(7),30)],fill=LG,width=2)
    ell(d,15.5,14,8,8,DG); ell(d,15.5,14,6,6,[AM,LG,W][f]); ell(d,15.5,14,2.5,2.5,R); d.rectangle([12,2,19,6],fill=DG); d.rectangle([14,0,17,2],fill=LG); return outline(im)
BOSSES=[harrow,boiler,vane,chiller,dredge,signal,prism,magna,crasher,sentinel,lathe,governor,core,drum,rotor,press,lamp]
BOSS=[[b(f) for f in range(3)] for b in BOSSES]
# ---- font, 5x7 rows ----
F={}
def g(c,s): F[c]=[int(x,16) for x in s.split()]
for c,s in {'A':'0E 11 11 1F 11 11 11','B':'1E 11 11 1E 11 11 1E','C':'0E 11 10 10 10 11 0E','D':'1E 11 11 11 11 11 1E','E':'1F 10 10 1E 10 10 1F','F':'1F 10 10 1E 10 10 10','G':'0E 11 10 17 11 11 0F','H':'11 11 11 1F 11 11 11','I':'0E 04 04 04 04 04 0E','J':'07 02 02 02 02 12 0C','K':'11 12 14 18 14 12 11','L':'10 10 10 10 10 10 1F','M':'11 1B 15 15 11 11 11','N':'11 19 15 13 11 11 11','O':'0E 11 11 11 11 11 0E','P':'1E 11 11 1E 10 10 10','Q':'0E 11 11 11 15 12 0D','R':'1E 11 11 1E 14 12 11','S':'0F 10 10 0E 01 01 1E','T':'1F 04 04 04 04 04 04','U':'11 11 11 11 11 11 0E','V':'11 11 11 11 11 0A 04','W':'11 11 11 15 15 1B 11','X':'11 11 0A 04 0A 11 11','Y':'11 11 0A 04 04 04 04','Z':'1F 01 02 04 08 10 1F',
'0':'0E 11 13 15 19 11 0E','1':'04 0C 04 04 04 04 0E','2':'0E 11 01 06 08 10 1F','3':'1F 02 04 02 01 11 0E','4':'02 06 0A 12 1F 02 02','5':'1F 10 1E 01 01 11 0E','6':'06 08 10 1E 11 11 0E','7':'1F 01 02 04 08 08 08','8':'0E 11 11 0E 11 11 0E','9':'0E 11 11 0F 01 02 0C',
' ':'0 0 0 0 0 0 0','.':'0 0 0 0 0 0C 0C',',':'0 0 0 0 0C 04 08','!':'04 04 04 04 04 00 04','?':'0E 11 01 02 04 00 04','-':'0 0 0 1F 0 0 0',"'":'04 04 08 0 0 0 0',':':'0 0C 0C 0 0C 0C 0','+':'0 04 04 1F 04 04 0','/':'01 01 02 04 08 10 10'}.items(): g(c,s)
def glyph(c,fg=1,bg=0):
    im=Image.new('P',(8,8),bg);p=im.load()
    for y,r in enumerate(F[c]):
        for x in range(5):
            if r>>(4-x)&1:p[x+1,y]=fg
    return im
def show(im,pal,s):
    o=Image.new('RGB',im.size);q=o.load();p=im.load()
    for y in range(im.height):
        for x in range(im.width):
            q[x,y]=tuple(v*85 for v in pal[p[x,y]]) if p[x,y] or pal is not SPAL else (60,90,110)
    return o.resize((im.width*s,im.height*s),0)
if __name__=='__main__':
    fr=HERO+[beetle(0),beetle(1),moth(0),moth(1),pod(0),pod(1),hopper(0),hopper(1),vent(0),roller(0),roller(1),crusher(),shield(0),shield(1),gunner(0),gunner(1),small(),mid(),big(0),big(1),seed(),saw(0),saw(1),frost(),anchor(),pulse(),beam(),nut(),swirl(),flame(0),boom(0),boom(1),boom(2),battery(G),battery(BL)]+sum(BOSS,[])
    sh=Image.new('RGB',(1240,980));x=y=0
    for f in fr:
        i=show(f,SPAL,4)
        if x+i.width>1240:x=0;y+=134
        sh.paste(i,(x,y));x+=i.width+4
    sh.save('shots/spr.png')
