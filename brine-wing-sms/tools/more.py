"""Original art for the later seas (3 ice, 4 wreck, 5 glow, 6 heart), extra foes, and the story scenes."""
import numpy as np, math, random
from PIL import Image, ImageDraw
import art as A
H=A.HUDC
PAL={3:[(0,0,0),(0,1,1),(0,1,2),(0,2,2),(1,2,3),(2,3,3),(0,0,2),(0,1,3),(1,1,3),(1,2,3),(2,3,3),(3,3,3)]+H,
 4:[(0,0,0),(0,1,0),(1,1,0),(0,0,0),(0,1,1),(1,2,1),(1,0,0),(1,1,1),(2,1,0),(2,1,1),(2,2,2),(3,2,1)]+H,
 5:[(0,0,0),(1,0,1),(1,0,2),(2,0,2),(3,0,2),(3,2,3),(0,1,0),(0,1,1),(0,2,1),(1,2,0),(1,3,1),(3,3,1)]+H,
 6:[(0,0,0),(0,0,0),(1,0,0),(1,0,1),(2,0,1),(3,0,1),(0,0,1),(1,1,1),(2,1,1),(2,2,2),(3,2,2),(3,3,3)]+H}
RECT=(2,4)
def far(L):
    d=np.full((32,32),1); m=np.full((32,32),-1); w=lambda a,c:(a-c+16)%32-16
    for y in range(32):
        for x in range(32):
            if L==3:
                if (x*2+y)%32 in(0,1) or (x*2-y)%32==0: d[y][x]=2
                for cx,cy,r in((8,9,8),(24,23,9),(25,5,4),(6,26,4)):
                    a,b=w(x,cx),w(y,cy); v=abs(a)*1.5+abs(b)
                    if v<r: m[y][x]=5 if a<0 and b<0 and v>r-3 else 4 if a<=0 else 3
            elif L==4:
                if (y+int(2*math.sin(x*math.pi/8)))%8==0: d[y][x]=2
                for k,(cx,sh) in enumerate(((8,0),(24,8))):        # hanging chains
                    b=(y+sh)%16; a=w(x,cx)
                    if b<10:
                        v=(a/3.4)**2+((b-4.5)/5)**2
                        if .45<v<1.05: m[y][x]=5 if a<0 and b<5 else 4
                    elif abs(a)<=1: m[y][x]=3 if a else 4
            elif L==5:
                if math.sin(x*math.pi/8)*math.sin(y*math.pi/8)>.55: d[y][x]=2
                for cx,cy,r in((8,8,6.5),(24,24,7.5),(26,7,3),(7,25,3)):
                    a,b=w(x,cx),w(y,cy); q=math.hypot(a,b); t=math.atan2(b,a); e=r*(.68+.32*math.cos(5*t+cx))
                    if q<e: m[y][x]=5 if q<1.6 else 4 if q<e*.55 else 3
            else:
                v=math.sin((x+2*math.sin(y*math.pi/8))*math.pi/16*2)+math.sin((y+3*math.sin(x*math.pi/16))*math.pi/8)
                if abs(v)<.3: d[y][x]=2
                for cx,cy,r in((9,8,6),(24,24,7)):
                    a,b=w(x,cx),w(y,cy); q=math.hypot(a,b)
                    if q<r: m[y][x]=(5 if a+b<-2 else 4) if r-2.2<q else 3 if q>2 else 5
    return d,m
def tex(L):
    R=random.Random(70+L); t=np.zeros((32,32),int)
    if L==3 or L==6:
        P=[(R.random()*32,R.random()*32) for _ in range(11 if L==3 else 18)]
        for y in range(32):
            for x in range(32):
                q=sorted((math.hypot(A.wrapd(x,a),A.wrapd(y,b)),a,b) for a,b in P); e=q[1][0]-q[0][0]
                a=(x-q[0][1]+16)%32-16; b=(y-q[0][2]+16)%32-16
                if L==3: t[y][x]=10 if e<.7 else 9 if a-b>3 else 7 if a-b<-3 else 8
                else: t[y][x]=6 if e<1 else 10 if a+b<-3 else 7 if a+b>3 else 9 if e>3.4 else 8
    elif L==4:
        for y in range(32):
            for x in range(32):
                u,v=x%16,(y+(8 if x//16 else 0))%16; q=8
                if u==0 or v==0: q=10
                if u==15 or v==15: q=6
                if u%4==2 and v in(2,13): q=11 if v==2 else 6
                if math.sin(x*.9+y*.35)+math.sin(y*.8-x*.2)>1.25: q=9 if q==8 else q
                if 5<=u<=10 and 6<=v<=9 and (x//16+y//16)%2: q=6 if v%2 else 7
                t[y][x]=q
    else:
        for y in range(32):
            for x in range(32):
                v=math.sin(x*math.pi/8+math.sin(y*math.pi/8)*1.4)+math.cos(y*math.pi/8+math.sin(x*math.pi/16)*2)
                t[y][x]=6 if v<-1.1 else 7 if v<-.1 else 8 if v<1.1 else 9
        for _ in range(9):
            a,b=R.randrange(32),R.randrange(32)
            for dx,dy,c in((0,0,11),(1,0,10),(0,1,10),(1,1,9)): t[(b+dy)%32][(a+dx)%32]=c
    return t
def deco(L,k,a):
    b=A.ball
    if L==3:
        for i,(x,y,h) in enumerate(((4,14,11),(9,15,14),(13,14,8)) if k==0 else ((3,12,7),(7,15,10),(12,15,13))):
            for q in range(h):
                for s in range(-2,3):
                    if abs(s)<=min(2,q/2.5) and 0<=x+s<16: a[y-h+q+1][x+s]=11 if s<0 else 5 if s==0 else 7
    elif L==4:
        for y in range(16):
            for x in range(16):
                q=math.hypot(x-7.5,y-7.5); an=math.atan2(y-7.5,x-7.5)
                if q<7.4: a[y][x]=0 if q>6.4 else 10 if q>4.8 and x+y<14 else 7 if q>4.8 else (6 if k else 0)
                if q<4.8 and (abs(math.sin(an*2))<.3): a[y][x]=9
                if q<1.8: a[y][x]=11
    elif L==5:
        for x,y,r in(((5,6,4.6),(11,11,4.2)) if k==0 else ((8,8,6.6),)):
            b(a,x,y,r,[3,4,4,5],0); a[int(y-r/2)][int(x-1)]=11; a[int(y)][int(x+1)]=5
    else:
        b(a,8,8,7.4,[7,8,9,10,11],0); b(a,8,8,4.4,[0,3,4],0); b(a,8,8,2.2,[4,5,5] if k==0 else [11,11],None)
    return a
def boss_shape(c,L):
    R=[6,7,8,9,10,11]
    if L==3:    # RIME LANTERN: a lamp of living ice
        for k in range(5): c.poly([(60-k*9,30),(52-k*9,30),(50-k*10,58-k*5)],R[1:])
        c.poly([(34,28),(10,14),(16,30),(4,38),(18,56),(34,48)],R[:5])
        c.poly([(64,0),(44,6),(24,24),(34,40),(64,48)],R); c.poly([(64,4),(50,9),(36,24),(64,20)],R[2:])
        pod=(18,38,6.5); eye=(64,32,14)
        c.ell(18,38,11,11,R)
    elif L==4:  # THE UNDERTOW: salvage dredger gone feral
        c.poly([(64,2),(40,2),(30,14),(26,40),(44,58),(64,62)],R[:5]); c.poly([(64,6),(44,6),(36,16),(64,16)],R[1:])
        for i in range(4): c.ell(38+i*7,20,1.8,1.8,[10,11],0)
        c.poly([(30,16),(10,6),(2,14),(10,26),(30,28)],R[:5])
        c.poly([(8,24),(4,34),(10,34),(14,24)],R); c.ell(16,42,13,13,R,0,3.2)
        c.poly([(5,52),(10,63),(15,54)],R[2:]); c.poly([(17,54),(22,63),(27,52)],R[2:])
        for i in range(3): c.poly([(46+i*7,56+i),(52+i*7,58+i),(48+i*7,63)],[10,11])
        pod=(16,42,6.5); eye=(64,38,14)
    elif L==5:  # MOTHER BLOOM
        for k in range(12):
            t=k*math.pi/6+.26; c.ell(64+31*math.cos(t),31+21*math.sin(t),12,9,[7,8,9,10,11],0)
        for k in range(8):
            t=k*math.pi/4+.39; c.ell(64+18*math.cos(t),31+14*math.sin(t),9,8,[3,3,4,5],0)
        c.poly([(36,34),(24,30),(16,38),(20,46),(38,42)],R[:5]); c.ell(17,43,13,12,[3,3,4,4,5],0)
        c.poly([(8,50),(6,62),(14,55)],R[1:]); c.poly([(18,54),(20,63),(26,52)],R[1:])
        pod=(17,43,6.5); eye=(64,31,13)
    else:       # THE STILLHEART
        for k in range(5): c.poly([(62,6+k*9),(34-k*2,2+k*9),(16+k*4,12+k*10),(34,10+k*9),(62,13+k*9)],R[1:])
        c.poly([(56,0),(48,0),(48,16),(56,16)],[3,4,5]); 
        c.ell(52,24,20,18,[2,3,3,4,4,5]); c.poly([(64,14),(36,34),(50,54),(64,63)],[2,3,4,4],0); c.ell(64,34,24,20,[3,3,4,4,5],None)
        c.poly([(40,28),(26,34),(24,42),(42,40)],[2,3,4,5]); c.ell(16,42,14,14,R)
        for k in range(3): c.poly([(5+k*8,54),(12+k*8,54),(8+k*8,63)],R[2:])
        pod=(16,42,6.5); eye=(64,34,14)
    return pod,eye
FOES=["""
.......7
......77
......74
.....774
.....744
..7.7764
..777647
...76647
.7.76667
.7755667
..755666
...55566
....5556
.....555
......15
.......1""","""
.....111
...11999
..1999aa
.199a44a
.19aa14a
.199aa9a
..1999aa
...19999
....1999
.....199
.....199
....1991
....1991
.....199
......19
.......1""","""
......19
..11..1b
.1981111
.1911222
..112333
..123344
.1123444
19123489
1b123498
.1122333
..112222
..111222
.1911111
.1981.11
..11..19
.......1""","""
...1...1
....1111
..1199aa
.119aaab
..19aa44
1.9aab14
119aab11
.19aabbb
.199abb1
119aaabb
1.199aab
..1999aa
.11199aa
...11999
..1..111
.......1""","""
.11.....
1ff11..1
1fdff1.4
1fddff11
1fd4ddfd
.1fddfdc
..1fffdc
...11fdc
..1dd1fd
.1dc4d1d
.1dccd1c
..1dd11c
...11..1
.......c
.......c
.......1""","""
.1111111
12333333
13344444
13211111
13217777
13217666
13217644
13217647
13217647
13217644
13217666
13211777
13332111
12223333
.1111222
....1181"""]
def foes():
    out=[]
    for i,f in enumerate(FOES):
        a=A.half(f); b=a.copy()
        if i in(0,1,3): b=np.roll(a,1,0); b[0]=0
        if i==4: b[:,1:6]=a[:,0:5]; b[:,0]=0; b[:,10:15]=a[:,11:16]; b[:,15]=0
        if i==2: b[a==9]=11; b[a==8]=10; b[a==11]=9
        if i==5: b[a==7]=6; b[a==6]=7
        if i==3: b[1:15,1:15]=np.where(a[1:15,1:15]==9,10,b[1:15,1:15])
        out.append([a,b])
    return out

# ---------- story pictures: 256x112, 13 free colours, index 14 = pulsing light ----------
W_,H_=256,112
class Sc:
    def __init__(s,top,bot):
        g=np.linspace(0,1,H_)[:,None,None]; s.a=np.broadcast_to(np.array(top)*(1-g)+np.array(bot)*g,(H_,W_,3)).copy(); s.gl=np.zeros((H_,W_),bool)
        s.yy,s.xx=np.mgrid[0:H_,0:W_]+.5
    def mask(s,pts):
        im=Image.new('L',(W_*4,H_*4)); ImageDraw.Draw(im).polygon([(x*4,y*4) for x,y in pts],fill=255); return np.array(im.resize((W_,H_),Image.BOX))/255.
    def poly(s,pts,col,col2=None,horiz=False):
        m=s.mask(pts)[:,:,None]; c=np.array(col,float)
        if col2 is not None:
            q=[p[0 if horiz else 1] for p in pts]; t=np.clip(((s.xx if horiz else s.yy)-min(q))/(max(q)-min(q)+1e-6),0,1)[:,:,None]; c=c*(1-t)+np.array(col2)*t
        s.a=s.a*(1-m)+c*m
    def disc(s,cx,cy,r,col,ry=None,shade=None):
        ry=ry or r; d=np.hypot((s.xx-cx)/r,(s.yy-cy)/ry); m=np.clip((1-d)*min(r,ry)+.5,0,1)[:,:,None]; c=np.array(col,float)
        if shade is not None:
            t=np.clip(((s.xx-cx)/r*.6+(s.yy-cy)/ry*.6+.5),0,1)[:,:,None]; c=c*(1-t)+np.array(shade)*t
        s.a=s.a*(1-m)+c*m; return d
    def glow(s,cx,cy,r,col,k=1.): 
        d=np.hypot(s.xx-cx,s.yy-cy)/r; s.a+=np.clip(1-d,0,1)[:,:,None]**1.6*np.array(col)*k
    def light(s,cx,cy,r,ry=None): s.gl|=np.hypot((s.xx-cx)/r,(s.yy-cy)/(ry or r))<1
    def stars(s,n,seed,y1=H_):
        R=random.Random(seed)
        for _ in range(n): s.a[R.randrange(y1),R.randrange(W_)]=R.choice([(3,3,3),(2,2,3),(1,1,2)])
def big_manta(s,cx,cy,k,body=(3,3,3),dark=(1,1,2),acc=(3,1,2)):
    P=lambda q:[(cx+x*k,cy+y*k) for x,y in q]
    for m in(-1,1):
        s.poly(P([(0,-10),(m*8,-6),(m*22,-1),(m*36,9),(m*20,7),(m*9,11),(0,12)]),body,dark)
        s.poly(P([(m*9,-3),(m*30,7),(m*18,5),(m*9,8)]),acc)
        s.poly(P([(m*3,-12),(m*6,-17),(m*7,-8)]),body,dark)
        s.poly(P([(m*3,11),(m*5,17),(m*8,10)]),dark)
    s.poly(P([(0,-14),(5,-6),(5,8),(0,14),(-5,8),(-5,-6)]),(3,3,3),(2,2,2))
    s.disc(cx,cy-4*k,3.2*k,(1,3,3),5*k,(0,1,2))
def scene(n):
    R=random.Random(n)
    if n==0:      # the drowned moon
        s=Sc((0,0,0),(0,0,1)); s.stars(90,1); s.disc(40,150,98,(2,1,1),shade=(0,0,0),ry=80)
        for r in(1.18,1.26,1.34):
            d=abs(np.hypot((s.xx-40)/98,(s.yy-100)/44)-r); s.a[(d<.022)]=(2,2,1)
        d=s.disc(170,54,42,(0,2,3),shade=(0,0,1)); i=d<1
        v=np.sin(s.xx*.16+2*np.sin(s.yy*.11))+np.sin(s.yy*.33+s.xx*.05)
        s.a[i&(v>1.25)]=(2,3,3); s.a[i&(v<-1.5)]=(0,1,2)
        s.glow(156,38,26,(1,1,0),.7); s.light(176,66,2); s.light(190,50,1.5); s.light(163,72,1.5)
    elif n==1:    # engines waking in the deep
        s=Sc((0,2,2),(0,0,0))
        for x in(40,90,150,205): s.poly([(x,0),(x+16,0),(x+46,112),(x-20,112)],(0,1.6,2),(0,0,.3))
        for cx,h,w in((52,62,34),(128,86,48),(208,58,30)):
            s.poly([(cx-w,112),(cx-w*.8,112-h*.6),(cx-w*.35,112-h),(cx+w*.35,112-h),(cx+w*.8,112-h*.6),(cx+w,112)],(1,1,1),(0,0,.4))
            for k in(-1,1):
                s.poly([(cx+k*w*.7,112-h*.55),(cx+k*w*1.15,112-h*.8),(cx+k*w*1.3,112-h*.3),(cx+k*w*.9,112)],(1,.6,1),(0,0,0))
            ey=112-h*.58; s.disc(cx,ey,w*.42,(0,0,0),w*.3); s.glow(cx,ey,w*.9,(1.6,.3,0)); s.light(cx,ey,w*.3,w*.17)
            s.a[(abs(s.xx-cx)<w*.05)&(abs(s.yy-ey)<w*.2)]=0; s.gl&=~((abs(s.xx-cx)<w*.05)&(abs(s.yy-ey)<w*.2))
        for _ in range(40): x,y=R.randrange(256),R.randrange(100); s.a[y,x]=(1,3,3)
    elif n==2:    # Tidehold under the storm
        s=Sc((0,0,1),(1,1,2))
        for k in range(7): s.disc(R.randrange(256),6+R.randrange(18),36,(1,1,1),9,shade=(0,0,1))
        s.a[(abs(s.xx-(206+4*np.sin(s.yy*.5)+s.yy*.15))<1)&(s.yy<56)]=(3,3,3)
        s.poly([(150,112),(172,62),(198,42),(228,38),(256,46),(256,112)],(0,1,2),(0,0,1)); s.poly([(172,62),(198,42),(228,38),(212,48),(196,60),(188,74)],(2,3,3),(0,2,3))
        for x,y,w,h in((18,52,26,60),(48,36,22,76),(74,56,30,56),(108,46,18,66)):
            s.poly([(x,y),(x+w,y),(x+w-3,112),(x+3,112)],(1,.5,0),(0,0,0)); s.poly([(x-4,y),(x+w/2,y-14),(x+w+4,y)],(2,1,0),(1,0,0))
            for q in range(2):
                for p in range(max(1,w//12)): s.light(x+7+p*11,y+10+q*13,2.2,3)
        s.poly([(4,80),(136,80),(136,85),(4,85)],(2,1,1),(1,0,0))
        v=s.yy>94+3*np.sin(s.xx*.11); s.a[v]=(0,1,2); s.a[v&(s.yy<97+3*np.sin(s.xx*.11))]=(1,3,3); s.a[v&(np.sin(s.xx*.2+s.yy)>.9)]=(0,2,2)
    elif n==3:    # the craft on its cradle
        s=Sc((0,0,0),(1,0,1))
        for k in range(6): q=k*16; s.poly([(q,0),(q+7,0),(70+q*.5,112),(66+q*.5,112)],(1,1,1),(0,0,0)); s.poly([(256-q,0),(249-q,0),(186-q*.5,112),(190-q*.5,112)],(1,1,1),(0,0,0))
        s.poly([(20,112),(70,88),(186,88),(236,112)],(1,1,2),(0,0,0)); s.glow(128,52,70,(0,1.1,1.6)); big_manta(s,128,54,2.5)
        for x in(30,226): 
            for y in(18,42,66): s.light(x,y,3)
    elif n==4:    # the heart breaks
        s=Sc((1,0,0),(0,0,0)); s.glow(128,56,90,(2.6,1.2,.6))
        for k in range(14):
            t=k*2*math.pi/14+.1; s.poly([(128,56),(128+190*math.cos(t),56+190*math.sin(t)),(128+190*math.cos(t+.13),56+190*math.sin(t+.13))],(3,2,1),(3,1,0))
        s.disc(112,46,26,(2,0,1),shade=(0,0,0)); s.disc(144,46,26,(2,0,1),shade=(0,0,0)); s.poly([(87,54),(169,54),(128,104)],(1.4,0,1),(0,0,0))
        z=[(126,24),(134,38),(122,48),(136,60),(124,72),(130,96)]
        for (a,b),(c,d) in zip(z,z[1:]):
            for q in np.linspace(0,1,24): s.light(a+(c-a)*q,b+(d-b)*q,2.2)
        for a,b,c,d in((134,38,158,32),(122,48,96,40),(136,60,156,66),(124,72,104,66)):
            for q in np.linspace(0,1,20): s.light(a+(c-a)*q,b+(d-b)*q,1.3)
    elif n==5:    # the water draws back at dawn
        s=Sc((1,1,2),(3,2,1)); s.disc(128,70,26,(3,3,2)); s.glow(128,70,80,(.8,.7,0))
        for x,w,h in((14,22,50),(44,14,66),(66,26,38),(170,20,58),(196,30,44),(232,16,68)):
            s.poly([(x,96),(x+2,96-h),(x+w/2,96-h-10),(x+w-2,96-h),(x+w,96)],(1,0,1),(2,1,1)); 
            for q in range(int(h//14)): s.light(x+w/2,96-h+8+q*13,1.4,2.2)
        v=s.yy>88+1.5*np.sin(s.xx*.1); s.a[v]=(0,1,2); s.a[v&(abs(s.xx-128)<18+(s.yy-88)*1.2)&(np.sin(s.yy*2.1+s.xx*.12)>0)]=(3,2,1); s.a[v&(np.sin(s.xx*.17+s.yy*1.3)>.86)]=(1,2,3)
        big_manta(s,128,34,.85)
    else:         # Ossa, green again
        s=Sc((0,0,0),(0,0,1)); s.stars(110,9); d=s.disc(128,58,48,(1,2,3),shade=(0,0,1)); i=d<1
        v=np.sin(s.xx*.09+1.7*np.sin(s.yy*.08))+np.sin(s.yy*.12+s.xx*.04+1); lit=(s.xx-128)*.6+(s.yy-58)*.6<16
        s.a[i&(v>.55)&lit]=(1,3,1); s.a[i&(v>1.2)&lit]=(3,3,1); s.a[i&(v>.55)&~lit]=(0,1,0)
        s.glow(104,34,40,(1,1,.5),.6); s.disc(222,22,9,(3,2,2),shade=(1,0,0))
        for x,y in((140,78),(150,70),(146,88),(160,80)): s.light(x,y,1.5)
    a=np.clip(s.a,0,3); th=(np.tile(A.BAY,(H_//4,W_//4))[:,:,None]+.03); q=np.clip(np.floor(a+th),0,3).astype(int)
    # best 12 colours for this picture (0 black, 12 text shadow, 14 light, 15 white fixed)
    code=q[:,:,0]*16+q[:,:,1]*4+q[:,:,2]; cnt=np.bincount(code.ravel(),minlength=64); C=np.array([(i>>4,i>>2&3,i&3) for i in range(64)])
    D=((C[:,None]-C[None])**2*np.array([1,1.3,.8])).sum(2); fix=[0,A.HUDC[0][0]*16+A.HUDC[0][1]*4+A.HUDC[0][2],63]; ch=list(fix)
    for _ in range(12): cur=D[:,ch].min(1); ch.append(int(np.argmin([(np.minimum(cur,D[:,k])*cnt).sum() for k in range(64)])))
    slot=[0,12,15]+[1,2,3,4,5,6,7,8,9,10,11,13]; near=D[:,ch].argmin(1); out=np.array(slot)[near[code]]; out[s.gl]=14
    pal=[(0,0,0)]*16
    for k,c in zip(slot,ch): pal[k]=tuple(int(v) for v in C[c])
    pal[14]=[(3,3,1),(3,1,0),(3,3,1),(1,3,3),(3,3,2),(3,3,1),(3,3,1)][n]
    dim=[(1,1,2),(1,0,0),(3,2,0),(0,1,2),(3,1,0),(3,2,1),(1,2,0)][n]
    return out,pal,dim
def pack_scene(n,limit=330):
    a,pal,dim=scene(n); P=np.array(pal,float)*[1,1.15,.9]; cells=[a[y*8:y*8+8,x*8:x*8+8] for y in range(14) for x in range(32)]
    u={}; cnt=[]; mp=[]
    for c in cells:
        k=c.tobytes()
        if k not in u: u[k]=len(cnt); cnt.append([c,0])
        cnt[u[k]][1]+=1; mp.append(u[k])
    n0=len(cnt)
    if n0>limit:                 # merge the most alike tiles
        F=np.array([P[c].reshape(8,8,3) for c,_ in cnt]); L=F.reshape(n0,2,4,2,4,4*0+3) if 0 else F.reshape(n0,4,2,4,2,3).mean((2,4)).reshape(n0,-1); F=np.hstack([F.reshape(n0,-1)*.35,L*2])
        w=np.array([k for _,k in cnt],float); al=np.ones(n0,bool); par=list(range(n0))
        D=((F[:,None]-F[None])**2).sum(2)*np.minimum(w[:,None],w[None]); np.fill_diagonal(D,1e18)
        for _ in range(n0-limit):
            i,j=np.unravel_index(D.argmin(),D.shape); i,j=(i,j) if w[i]>=w[j] else (j,i)
            par[j]=i; al[j]=False; w[i]+=w[j]; D[j]=1e18; D[:,j]=1e18
        def f(i):
            while par[i]!=i: i=par[i]
            return i
        keep=[i for i in range(n0) if al[i]]; ix={k:q for q,k in enumerate(keep)}; mp=[ix[f(i)] for i in mp]; cnt=[cnt[i] for i in keep]
    return [c for c,_ in cnt],mp,pal,dim,n0
if __name__=='__main__':
    def im(a,p,s): q=np.array([[c*85 for c in t] for t in p],np.uint8); return Image.fromarray(q[np.clip(a,0,15)]).resize((a.shape[1]*s,a.shape[0]*s),0)
    o=Image.new('RGB',(1600,1560),(60,60,90))
    for n in range(7):
        t,m,p,d,n0=pack_scene(n); g=np.vstack([np.hstack([t[m[y*32+x]] for x in range(32)]) for y in range(14)]); o.paste(im(g,p,2),(n%3*530,n//3*232)); print('scene',n,'tiles',n0,'->',len(t))
    for i,L in enumerate((3,4,5,6)):
        b=A.boss(L); y=700+(i//2)*400; x=(i%2)*800
        o.paste(im(b[0],A.BGP[L],3),(x,y)); o.paste(im(b[2],A.BGP[L],3),(x+390,y))
        d,m=A.far_layers(L); c=np.where(m>=0,m,d); o.paste(im(np.tile(c,(1,2)),A.BGP[L],4),(x,y+200)); o.paste(im(A.tex(L),A.BGP[L],4),(x+265,y+200)); o.paste(im(np.hstack([A.deco(L,0),A.deco(L,1)]),A.BGP[L],4),(x+400,y+200))
    for i,(a,b) in enumerate(foes()): o.paste(im(np.hstack([a,b]),A.SPR,4),(i*140+530,480))
    o.save('prev.png')
