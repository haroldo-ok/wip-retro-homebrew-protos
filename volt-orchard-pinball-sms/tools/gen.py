#!/usr/bin/env python3
"""Table builder: gen.py OUT TABLE_FOLDER NUMBER [--preview]
Lower half of every table, collision maps and flippers here; drawing and packing in art.py."""
import numpy as np, math, os, sys
from PIL import Image
OUT=sys.argv[1] if len(sys.argv)>1 else 'build'
DIR=sys.argv[2].rstrip('/'); TB=int(sys.argv[3])
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE)
import layout
LAY=layout.load(DIR); UPPER=LAY.upper; target=LAY.target; BUMP=LAY.bumper
W,H=192,448; R=5.3
Y,X=np.mgrid[0:H,0:W].astype(float)

# ---------------------------------------------------------------- geometry
def cap(x0,y0,x1,y1,r,X=None,Y=None,r1=None):
    """signed distance + normal of a (tapered) capsule"""
    if X is None: X,Y=globals()['X'],globals()['Y']
    dx,dy=x1-x0,y1-y0; L=dx*dx+dy*dy
    t=np.clip(((X-x0)*dx+(Y-y0)*dy)/L,0,1) if L else 0*X
    ex,ey=X-(x0+t*dx),Y-(y0+t*dy); d=np.hypot(ex,ey)
    dd=np.maximum(d,1e-6); nx,ny=ex/dd,ey/dd
    if L:                      # exactly on the axis: choose a side
        z=d<1e-3; l=math.sqrt(L); nx=np.where(z,-dy/l,nx); ny=np.where(z,dx/l,ny)
    return d-(r if r1 is None else r+(r1-r)*t),nx,ny
def poly(pts,r):
    best=None; ins=np.zeros_like(X,bool)
    n=len(pts)
    for i in range(n):
        (ax,ay),(bx,by)=pts[i],pts[(i+1)%n]
        c=cap(ax,ay,bx,by,0)
        best=c if best is None else pick(best,c)
        ins^=((ay>Y)!=(by>Y))&(X<(bx-ax)*(Y-ay)/((by-ay) or 1e-9)+ax)
    d,nx,ny=best
    return np.where(ins,-d,d)-r,np.where(ins,-nx,nx),np.where(ins,-ny,ny)
def pick(a,b):
    m=b[0]<a[0]
    return tuple(np.where(m,q,p) for p,q in zip(a,b))
def union(l):
    o=l[0]
    for q in l[1:]: o=pick(o,q)
    return o
def mir(p): return [(176-x,y) for x,y in p]
one,zero=np.ones_like(X),np.zeros_like(X)

GEO='''
AC=(96,98); AR=90
rad=np.hypot(X-AC[0],Y-AC[1]); rr=np.maximum(rad,1e-6)
arch=(np.where(Y<98,AR-rad,999),-(X-AC[0])/rr,-(Y-AC[1])/rr)
left=(np.where(Y>=98,X-6,999),one,zero)
right=(np.where(Y>=98,186-X,999),-one,zero)
outer=union([arch,left,right])
lanewall=cap(171,94,171,460,1.5)
floor=cap(172,421,188,421,3)
inl=[]
for m in (0,1):
    f=(lambda p:mir(p)) if m else (lambda p:p)
    a,b=f([(21.5,324),(21.5,374)]); inl.append(cap(*a,*b,1.8))
    a,b=f([(21.5,374),(49,393)]); inl.append(cap(*a,*b,1.8))
S=[(41,317),(41,355),(61,374)]
slingW=[]; slingK=[]
for m in (0,1):
    p=mir(S) if m else S
    slingW.append(poly(p,3))
    q=[(43.5,322),(60.5,370)]; a,b=mir(q) if m else q
    slingK.append(cap(*a,*b,3.6))
stand=[cap(170,281+16*i,170,291+16*i,4) for i in range(2)]+[cap(6,281+16*i,6,291+16*i,4) for i in range(2)]
standC=[(np.where(X<171,a,999),b,c) for a,b,c in stand]
g=1/math.sqrt(2); gate=cap(172,93,185,80,1.0); gate=(gate[0],-g*one,-g*one)
l=math.hypot(20,12); gate2=cap(6,138,26,150,1.0); gate2=(gate2[0],12/l*one,-20/l*one)

solid=[]; rods=[]; NAMES={}
for lst,src in ((solid,LAY.solid),(rods,LAY.rods)):
    for nm_,kd_,v_ in src:
        q_=cap(*v_) if kd_=='rod' else poly(list(zip(v_[1::2],v_[2::2])),v_[0])
        lst.append(q_); NAMES.setdefault(nm_,[]).append(q_)
for nm_ in NAMES: globals()[nm_]=NAMES[nm_][0] if nm_ in ('roof','house') else NAMES[nm_]      # art.py uses parts by name
bump=[cap(x,y,x,y,13) for x,y in BUMP]
drop=[cap(x+2.5,y,x+12.5,y,3.2) for x,y in target]
rails=rods+inl
walls=[outer,lanewall,floor]+solid
'''
exec(GEO)
static=[(1,q) for q in walls+rails+slingW]+[(2,slingK[0]),(3,slingK[1])]+[(4+i,b) for i,b in enumerate(bump)]
dyn=[(7+i,q) for i,q in enumerate(drop)]+[(11+i,q) for i,q in enumerate(standC)]+[(15,gate),(16,gate2)]
def combine(l):
    d=np.full_like(X,999); nx=zero.copy(); ny=zero.copy(); i=np.zeros((H,W),int)
    for k,(a,b,c) in l:
        m=a<d; d=np.where(m,a,d); nx=np.where(m,b,nx); ny=np.where(m,c,ny); i=np.where(m,k,i)
    return d,nx,ny,i
# only the lane's own walls may be felt inside the launch lane
lane=(X>171)&(Y>98)
static=[(k,q) if any(q is w for w in (outer,lanewall,floor)) else (k,(np.where(lane,999,q[0]),q[1],q[2])) for k,q in static]
sd,sx,sy,si=combine(static); dd,dx_,dy_,di=combine(dyn)
u=(sd>=R)&(dd<R)
d=np.where(u,dd,sd); nx=np.where(u,dx_,sx); ny=np.where(u,dy_,sy); oid=np.where(u,di,si)
hit=d<R
depth=np.clip(np.round(R-d),0,7).astype(int)
obj=np.where(hit,oid|(depth<<5),0).astype(np.uint8)
ang=np.where(obj>0,np.round(np.arctan2(ny,nx)*128/math.pi).astype(int)&255,0).astype(np.uint8)   # only read where something is touched
banks=[]
for pl in (obj,ang):
    for b in range(7):
        pg=np.zeros((64,256),np.uint8); pg[:,:W]=pl[b*64:b*64+64]
        banks.append(pg.tobytes())
# flippers (left; right one is mirrored at run time): 17 positions, 48x48 ball centres,
# a depth map and an angle map each, three positions to a bank
PIV=(54,398); FL=27
fang=[math.radians(27-3.5*i) for i in range(17)]
fb=bytearray(6*16384)
fy,fx=np.mgrid[0:48,0:48].astype(float); fx-=11; fy-=24
for i,a in enumerate(fang):
    q,mx,my=cap(0,0,FL*math.cos(a),FL*math.sin(a),4.5,fx,fy,3)
    dp=np.clip(np.round(R-q),0,7)+1; dp=np.where(q<R,dp,0).astype(np.uint8)
    an=(np.round(np.arctan2(my,mx)*128/math.pi).astype(int)&255).astype(np.uint8)
    o=(i//3)*16384+(i%3)*4608; fb[o:o+2304]=dp.tobytes(); fb[o+2304:o+4608]=an.tobytes()
open(OUT+'/flip.bin','wb').write(bytes(fb))      # shared by every flipper on both tables

# ---------------------------------------------------------------- font 5x7
F={'A':'0E11111F111111','B':'1E11111E11111E','C':'0E11101010110E','D':'1E11111111111E','E':'1F10101E10101F',
'F':'1F10101E101010','G':'0E11101711110F','H':'1111111F111111','I':'0E04040404040E','J':'0702020202120C','K':'11121418141211',
'L':'1010101010101F','M':'111B1515111111','N':'11191915131311','O':'0E11111111110E','P':'1E11111E101010','Q':'0E11111115120D',
'R':'1E11111E141211','S':'0F10100E01011E','T':'1F040404040404','U':'1111111111110E','V':'11111111110A04','W':'11111115151B11',
'X':'11110A040A1111','Y':'11110A04040404','Z':'1F01020408101F','0':'0E11131519110E','1':'040C040404040E','2':'0E11010204081F',
'3':'1F02040201110E','4':'02060A121F0202','5':'1F101E0101110E','6':'0608101E11110E','7':'1F010204080808','8':'0E11110E11110E',
'9':'0E11110F01020C','!':'04040404040004','-':'0000001F000000','.':'00000000000C0C','+':'0004041F040400',' ':'00000000000000','<':'02060E1E0E0602','>':'080C0E0F0E0C08'}
GLY=' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!-.+<>'
def glyph(ch):
    a=np.zeros((7,5),bool); s=F[ch]
    for r in range(7):
        v=int(s[2*r:2*r+2],16)
        for c in range(5): a[r,c]=v>>(4-c)&1
    return a
def bold(ch):
    a=np.zeros((8,8),bool); q=glyph(ch); a[:7,1:6]|=q; a[:7,2:7]|=q; return a
def text(img,x,y,s,col,b=True):
    for ch in s:
        q=bold(ch); sub=img[y:y+8,x:x+8]; sub[q]=col; x+=8

exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'art.py')).read())
