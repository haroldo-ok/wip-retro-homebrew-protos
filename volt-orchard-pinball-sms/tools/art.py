# Volt Orchard art, tiles and tables (run by gen.py). Art is painted in RGB with
# anti-aliased shapes, then every 8x8 tile picks whichever of the two 16-colour
# palettes fits it best.
import random, struct, re
Xi,Yi=X.astype(int),Y.astype(int)
X=X+.5; Y=Y+.5; exec(GEO)          # paint at pixel centres so x and 175-x mirror exactly
Xs=np.minimum(Xi,175-Xi)
hx=lambda r,g,b:np.array([r,g,b],float)        # colours in SMS units, 0..3
K=hx(0,0,0); WH=hx(3,3,3); YE=hx(3,3,0); OR=hx(3,2,0); RD=hx(3,0,0); DR=hx(2,0,0); MR=hx(1,0,0); BR=hx(2,1,0)
GR=hx(0,2,0); LI=hx(1,3,0); DG=hx(0,1,0); CY=hx(0,2,3); PK=hx(3,1,2); GY=hx(2,2,2); DK=hx(1,1,1); CR=hx(3,3,2); NV=hx(0,0,1)
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16+1/32
def dith(rgb,yy,xx): return np.clip(np.floor(rgb+BAY[yy%4,xx%4][...,None]),0,3)
def grad(stops,y):
    ys=[q[0] for q in stops]; return np.stack([np.interp(y,ys,[q[1][i] for q in stops]) for i in range(3)],-1)
def paint(im,d,c,a=1.0):          # d: signed distance
    k=(np.clip(.5-d,0,1)*a)[...,None]; im[:]=im*(1-k)+np.asarray(c)*k
def ell(x,y,rx,ry):
    q=np.hypot((X-x)/rx,(Y-y)/ry); return (q-1)*min(rx,ry)
def seg(x0,y0,x1,y1,r,r1=None): return cap(x0,y0,x1,y1,r,r1=r1)[0]
def box(x0,y0,x1,y1): return np.maximum(np.maximum(x0-X,X-x1),np.maximum(y0-Y,Y-y1))
U=lambda l:np.minimum.reduce([q[0] if isinstance(q,tuple) else q for q in l])

# ---- ramp paths
def bez(p0,p1,p2,n=40): return [tuple((1-t)**2*a+2*t*(1-t)*b+t*t*c for a,b,c in zip(p0,p1,p2)) for t in np.linspace(0,1,n)]
RAMP=[layout.curve(LAY.ramp['ramp1'])]; RAMP.append([(176-x,y) for x,y in RAMP[0]] if LAY.ramp['ramp2']=='mirror' else layout.curve(LAY.ramp['ramp2']))
MIRROR_RAMPS=LAY.ramp['ramp2']=='mirror'
def pathify(raw):                 # a point every 2 px along the rail
    path=[raw[0]]; acc=0
    for a,b in zip(raw,raw[1:]):
        l=math.hypot(b[0]-a[0],b[1]-a[1])
        if l<1e-6: continue
        t=2-acc
        while t<=l: path.append((a[0]+(b[0]-a[0])*t/l,a[1]+(b[1]-a[1])*t/l)); t+=2
        acc=l-(t-2)
    return path
def raildist(raw,X_):              # distance to the rail centre line, and length along it
    pd=np.full((H,W),999.); pl=np.zeros((H,W)); acc=0
    for a,b in zip(raw,raw[1:]):
        l=math.hypot(b[0]-a[0],b[1]-a[1])
        if l<1e-6: continue
        d_=cap(*a,*b,0,X_,Y)[0]; t=np.clip(((X_-a[0])*(b[0]-a[0])+(Y-a[1])*(b[1]-a[1]))/l,0,l)+acc
        pl=np.where(d_<pd,t,pl); pd=np.minimum(pd,d_); acc+=l
    return pd,(acc-pl if TIES_FROM_FOOT else pl)
TIES_FROM_FOOT=True               # rail ties line up at the foot of the rails
RULE=[hx(0,0,1),hx(0,1,3),WH]     # panel divider: edge, body, centre
XM=np.minimum(X,176-X)            # mirrored x, for art that is symmetric about x=88

# ---- shared drawing
def insert(im,x,y,ch,on,c):
    r=np.hypot(X-x,Y-y); paint(im,r-7.7,K); paint(im,r-6.8,c if on else c*.34)
    paint(im,ell(x,y-3.6,4.4,2),WH if on else c*.67,.8 if on else .6)
    if ch: im[y-4:y+3,x-3:x+2][glyph(ch)]=K if on else c
def arrow(im,cx,cy,on,c):
    q=np.maximum(np.maximum(cy-7-Y,Y-cy-0),(np.abs(X-cx)-(Y-cy+7)*.95)*.7); q=np.minimum(q,np.maximum(np.abs(X-cx)-2.6,np.maximum(cy-1-Y,Y-cy-6)))
    paint(im,q-1,K); paint(im,q,c if on else c*.4)
    if on: paint(im,q+1.6,WH,.7)

TW,TH=256,192; ty,tx=np.mgrid[0:TH,0:TW]
E=lambda x,y,rx,ry:(np.hypot((tx-x)/rx,(ty-y)/ry)-1)*min(rx,ry)
SG=lambda a,b,c,d,r:cap(a,b,c,d,r,tx.astype(float),ty.astype(float))[0]
def logo(im,s_,x0,y0,k,cols):
    m=np.zeros((TH,TW),bool); x=x0
    for ch in s_:
        g=np.kron(glyph(ch),np.ones((k,k),bool)); m[y0:y0+7*k,x:x+5*k]|=g; m[y0:y0+7*k,x+1:x+5*k+1]|=g; x+=6*k
    # round the corners of the big pixels
    o=np.zeros_like(m)
    for dx in range(-3,4):
        for dy in range(-3,5): o|=np.roll(np.roll(m,dx,1),dy,0)
    im[o]=0
    rel=(ty-y0)/(7*k); c=dith(grad(cols,rel),ty,tx); im[m]=c[m]
    im[m&~np.roll(m,2,0)]=WH; im[m&~np.roll(m,-2,0)]=cols[-1][1]*np.array([.67,.5,.5])
def goal_disc(im,x,on,c):          # plain goal lamp, for tables without a picture of their own
    r=np.hypot(X-x,Y-288); paint(im,r-6.3,K); paint(im,r-5.3,c if on else c*.34); paint(im,ell(x,285.6,2.6,1.4),WH if on else c*.6)
def new(w=16): return np.zeros((16,w,3)),np.zeros((16,w),bool)
def put_(r,m,k,c): r[k]=c; m[k]=True
yy,xx=np.mgrid[0:16,0:16].astype(float)
exec(open(HERE+'/kit.py').read())
exec(open(DIR+'/art.py').read())
PATHS=[pathify(r) for r in RAMP]
im0,im1=table(0,0),table(1,1)
ti=title()

# ---------------------------------------------------------------- sprites (RGB, None = clear)
SPX=[]
def spr(rgb,m):
    for x in range(0,rgb.shape[1],8): SPX.append((rgb[:8,x:x+8],m[:8,x:x+8])); SPX.append((rgb[8:,x:x+8],m[8:,x:x+8]))
r,m=new(); q=np.hypot(xx-5,yy-5); put_(r,m,q<5.9,K); put_(r,m,q<5,DK); put_(r,m,np.hypot(xx-4.8,yy-4.5)<4.2,GY); put_(r,m,np.hypot(xx-4.2,yy-3.6)<2.6,WH); put_(r,m,np.hypot(xx-7,yy-7.4)<1,GY); spr(r,m)
for k in range(2):
    r,m=new(8); q=np.abs(xx[:,:8]-3.5)+np.abs(yy[:,:8]-3.5); put_(r,m,q<(4 if k else 2),YE)
    if not k: put_(r,m,((np.abs(xx[:,:8]-3.5)<1)|(np.abs(yy[:,:8]-3.5)<1))&(yy[:,:8]<8),YE)
    put_(r,m,q<2,WH); spr(r,m)
for k in (0,1): spr(*visitor(k))
r,m=new(); ax=np.abs(xx-6); put_(r,m,(yy<4)&(ax<6.5),K); put_(r,m,(yy<3)&(ax<6),WH); put_(r,m,(yy==2)&(ax<6),GY); put_(r,m,(yy>=4)&(ax<2),GY); put_(r,m,(yy>=4)&(yy%3<1)&(ax<3),OR); spr(r,m)
r,m=new(8); pts=[(5,0),(2,5),(5,6),(1,11),(4,11),(2,15)]
for (x0,y0),(x1,y1) in zip(pts,pts[1:]):
    n=max(abs(x1-x0),abs(y1-y0))*2
    for t in range(n+1):
        x=round(x0+(x1-x0)*t/n); y=round(y0+(y1-y0)*t/n); r[y,x]=WH; r[y,x+1]=YE; m[y,x:x+2]=True
spr(r,m)
TINY={'0':'7 5 5 5 7','1':'2 6 2 2 7','2':'7 1 7 4 7','3':'7 1 3 1 7','4':'5 5 7 1 1','5':'7 4 7 1 7','6':'7 4 7 5 7','7':'7 1 1 2 2','8':'7 5 7 5 7','9':'7 5 7 1 7','K':'5 5 6 5 5','X':'5 5 2 5 5','+':'0 2 7 2 0'}
def pop(s_,c):
    r,m=new(); g=np.zeros((16,16),bool); x=(16-4*len(s_))//2+(1 if len(s_)<4 else 0)
    for ch in s_:
        for j,v in enumerate(TINY[ch].split()):
            for i in range(3):
                if int(v)>>(2-i)&1: g[5+j,x+i]=True
        x+=4
    o=np.zeros_like(g)
    for a in (-1,0,1):
        for b in (-1,0,1): o|=np.roll(np.roll(g,a,0),b,1)
    put_(r,m,o,K); put_(r,m,g,c); spr(r,m)
for s_,c in zip(open(OUT+'/pops.txt').read().split(),(WH,YE,YE,YE,YE,CY)): pop(s_,c)      # amounts from settings/game.ini
print('sprite tiles',len(SPX)); assert len(SPX)<=48

# ---------------------------------------------------------------- palettes: two fitted jointly
MC=np.array([[r_,g_,b_] for b_ in range(4) for g_ in range(4) for r_ in range(4)],float)   # index = r|g<<2|b<<4
D=((((MC[:,None]-MC[None])*np.array([1.,1.25,.8]))**2).sum(-1))
code=lambda im:(im[...,0]+im[...,1]*4+im[...,2]*16).astype(int)
def tiles_of(c): h,w=c.shape; return c.reshape(h//8,8,w//8,8).transpose(0,2,1,3).reshape(-1,64)
C=lambda c:int(c[0]+c[1]*4+c[2]*16)
def fit(imgs,fix0,fix1):
    T_=np.concatenate([tiles_of(code(i)) for i in imgs]); T_=np.unique(T_,axis=0)
    Hh=np.zeros((len(T_),64)); 
    for i in range(64): np.add.at(Hh,(np.arange(len(T_)),T_[:,i]),1)
    def cost(p): return Hh@D[:,p].min(1)
    def choose(h,fix):
        p=list(fix)
        while len(p)<16:
            cur=D[:,p].min(1); g_=[(h@np.minimum(cur,D[:,k])) for k in range(64)]; p.append(int(np.argmin(g_)))
        return p
    best=None
    for seed in range(6):
        rg=np.random.RandomState(seed); warm=(Hh@(MC[:,0]+MC[:,1]-MC[:,2]))>rg.uniform(-20,60); a=~warm
        for it in range(12):
            p0,p1=choose(Hh[a].sum(0),fix0),choose(Hh[~a].sum(0),fix1); c0,c1=cost(p0),cost(p1); a=c0<=c1
        e=np.minimum(c0,c1).sum()
        if best is None or e<best[0]: best=(e,p0,p1)
    print('palette error per tile %.2f'%(best[0]/len(T_))); return best[1:]
def order(p,first,last):              # move fixed entries to their slots
    p=list(p); r_=[c for c in p]
    for c in first+last: r_.remove(c)
    return first+r_+last
FR=(0,4,8,12,16)                     # flipper positions that get their own picture
flips0=[flip_art(im0,i) for i in FR]
F0=[C(K),C(WH)]; F1=[C(K),C(K),C(DK),C(GY),C(WH),C(YE),C(OR),C(RD),C(GR),C(CY)]
P0,P1=fit([im0,im1]+flips0[::2],F0,F1); PAL=order(P0,[C(K)],[C(WH)]); SPAL=order(P1,[C(K),C(K)],[C(YE)])
Q0,Q1=fit([ti],F0,[C(K),C(YE)]); TP=order(Q0,[C(K)],[C(WH)]); TS=order(Q1,[C(K)],[C(YE)])

FX,FY,PB=0x4000,0x8000,0x2000
class Tiles:
    def __init__(s,p0,p1): s.l=[]; s.ix={}; s.p=(p0,p1); s.lut=[D[:,p].argmin(1) for p in (p0,p1)]; s.err=[D[:,p].min(1) for p in (p0,p1)]
    def addix(s,t,pb=0):
        t=np.asarray(t).astype(np.uint8)
        for f,v in ((0,t),(FX,t[:,::-1]),(FY,t[::-1]),(FX|FY,t[::-1,::-1])):
            k=v.tobytes()
            if k in s.ix: return s.ix[k]|f|pb
        s.ix[t.tobytes()]=len(s.l); s.l.append(t); return (len(s.l)-1)|pb
    def add(s,rgb):
        c=code(rgb); e=[x[c].sum() for x in s.err]; p=int(e[1]<e[0]); return s.addix(s.lut[p][c],PB*p)
    def grid(s,im,cx,cy,w,h): return [s.add(im[y*8:y*8+8,x*8:x*8+8]) for y in range(cy,cy+h) for x in range(cx,cx+w)]
def planar(t):
    b=np.packbits(np.stack([(t>>p)&1 for p in range(4)],1),axis=2); return b.reshape(-1).tobytes()
def fontto(T_):
    for ch in GLY:
        a=np.zeros((8,8),np.uint8); a[bold(ch)]=15; T_.l.append(a); T_.ix.setdefault(a.tobytes(),len(T_.l)-1)
T=Tiles(PAL,SPAL); fontto(T); NF=len(T.l)
# panel furniture: rule, bar, tall score digits
def one8(rows): 
    a=np.zeros((8,8,3)); 
    for y,c in rows: a[y]=c
    return a
HR=T.add(one8([(2,RULE[0]),(3,RULE[1]),(4,RULE[2]),(5,RULE[1]),(6,RULE[0])]))
vb=[]
for n in range(9):
    a=np.zeros((8,8,3)); a[1:7]=hx(1,1,1); a[2:6]=0; a[2:6,:n]=CY; a[2,:n]=WH; vb.append(T.add(a))
dg=[]
F['o']='0E11111111110E'
for ch in 'o123456789':
    g=np.kron(glyph(ch),np.ones((2,1),bool)); a=np.zeros((16,8,3)); m=np.zeros((16,8),bool); m[1:15,1:6]|=g; m[1:15,2:7]|=g
    for y in range(16): a[y][m[y]]=(WH if y<5 else YE)
    dg.append((T.add(a[:8]),T.add(a[8:])))
GLOBAL=len(T.l)
tmap=T.grid(im0,0,0,24,56); ntab=len(T.l)
ORDER=['S0','S1','S2','S3','L0','L1','L2','B0','B1','B2','T0','T1','T2','T3','V0','V1','V2','V3','RL','RR','KICK','SPIN','SL0','SL1','MS','MH','CELL','G0','G1','G2','G3','G4']
if sorted(o[0] for o in OB)!=sorted(ORDER): sys.exit('*** %s/art.py: OB must list exactly these parts: %s'%(DIR,' '.join(ORDER)))
OB.sort(key=lambda o:ORDER.index(o[0]))
obs=[(n,x,y,w,h,T.grid(im0,x,y,w,h),T.grid(im1,x,y,w,h)) for n,x,y,w,h in OB]; nob=len(T.l)
flt=[T.grid(f,6,47,5,5) for f in flips0]
if UPPER:                          # its picture lines up with the 8-pixel grid (layout.py checks)
    ux,uy,us=UPPER; UC=int(ux-(34 if us=='right' else 6))//8; UW=int(uy-22)//8
    upart=[flip_art(im0,i,(ux,uy),us=='right') for i in FR]
else: UC=UW=0; upart=[]
def mirror_im(f): g=f[:,:176][:,::-1]; return g
flr=[T.grid(mirror_im(f),11,47,5,5) for f in flips0]
flu=[T.grid(f,UC,UW,5,5) for f in upart]
print('tiles: fixed',GLOBAL,'table',ntab-GLOBAL,'objects',nob-ntab,'flippers',len(T.l)-nob)

# ---- share VRAM slots between tiles that can never be loaded together: the
# scroller keeps rows top..top+24 loaded, so row spans >=25 apart may share.
idx=lambda v:v&0x1fff
def allgrids(): return [(0,24,tmap)]+[(o[2],o[3],g_) for o in obs for g_ in o[5:7]]+[(47,5,g_) for g_ in flt+flr]+[(UW,5,g_) for g_ in flu]
def spans():
    sp_={}
    for y0,w,g_ in allgrids():
        for i,v in enumerate(g_):
            a,b=sp_.get(idx(v),(99,-1)); r_=y0+i//w; sp_[idx(v)]=(min(a,r_),max(b,r_))
    return sp_
def allocate():
    slot={i:i for i in range(GLOBAL)}; slots=[]
    for i,(a,b) in sorted(((i,s_) for i,s_ in span.items() if i>=GLOBAL),key=lambda q:(q[1][0],q[1][1])):
        best=None
        for k,m in enumerate(slots):
            lb=span[m[-1]][1]
            if a-lb>=25 and (best is None or lb>span[slots[best][-1]][1]): best=k
        if best is None: slots.append([i]); slot[i]=GLOBAL+len(slots)-1
        else: slots[best].append(i); slot[i]=GLOBAL+best
    return slot,slots
span=spans(); slot,slots=allocate(); print('raw tiles',len(T.l),'-> VRAM slots',GLOBAL+len(slots))
# merge the closest look-alikes until everything fits
pbs={}; cnt={}
for _,_,g_ in allgrids():
    for v in g_: pbs.setdefault(idx(v),set()).add(v&PB); cnt[idx(v)]=cnt.get(idx(v),0)+1
ids=[i for i in span if i>=GLOBAL and len(pbs[i])==1]
prgb=[MC[PAL],MC[SPAL]]; wt=np.array([1.,1.3,.8])
V={i:prgb[1 if PB in pbs[i] else 0][T.l[i]]*wt for i in ids}
def soft(t): # eye blurs dither: compare 2x2 averages as well as pixels
    return np.concatenate([(t.reshape(4,2,4,2,3).mean((1,3))*3).ravel(),(t*.6).ravel()])
A=np.stack([soft(V[i]) for i in ids]); pairs=[]
for f,ax in ((0,None),(FX,(1,)),(FY,(0,)),(FX|FY,(0,1))):
    B=np.stack([soft(V[i] if ax is None else np.flip(V[i],ax)) for i in ids])
    d_=((A[:,None]-B[None])**2).sum(-1); 
    for p,q in zip(*np.where(d_<140)):
        if p!=q: pairs.append((d_[p,q]*min(cnt[ids[p]],6),ids[p],ids[q],f))
lampid={idx(v) for o in obs if o[0][0] in 'LVMG' or o[0][:2] in('RL','RR') for g_ in o[5:7] for v in g_}      # keep lettering crisp
pairs.sort(); dead=set(); keep=set(); nm=0
for e,i,j,f in pairs:
    if GLOBAL+len(slots)<=400: break
    if i in lampid or i in dead or j in dead or i in keep or i not in span or j not in span: continue
    pj=PB if PB in pbs[j] else 0
    sub=lambda g_:[(j|((v&(FX|FY))^f)|pj) if idx(v)==i else v for v in g_]
    tmap=sub(tmap); obs=[o[:5]+(sub(o[5]),sub(o[6])) for o in obs]; flt=[sub(g_) for g_ in flt]; flr=[sub(g_) for g_ in flr]; flu=[sub(g_) for g_ in flu]
    dead.add(i); keep.add(j); nm+=1; span=spans(); slot,slots=allocate()
NSL=GLOBAL+len(slots); print('merged',nm,'worst error',round(e),'-> slots',NSL)
down=[[] for _ in range(56)]; up=[[] for _ in range(56)]
for m in slots:
    for j,i in enumerate(m):
        if j: down[span[i][0]].append(i)
        if j<len(m)-1: up[span[i][1]].append(i)
print('max tiles streamed per row',max(map(len,down+up)))
fl=lambda v:(0x200 if v&FX else 0)|(0x400 if v&FY else 0)|(0x800 if v&PB else 0)
if '--draft' not in sys.argv: assert NSL<=400
raw_t,raw_f,raw_u=tmap,flt,flu
rm=lambda v:slot.get(idx(v),0)|fl(v)
rem=lambda l:[rm(v) for v in l]
tmap=rem(tmap); obs=[(n,x,y,w,h,rem(p),rem(q)) for n,x,y,w,h,p,q in obs]; flt=[rem(g) for g in flt]; flr=[rem(g) for g in flr]; flu=[rem(g) for g in flu]

TT=Tiles(TP,TS); fontto(TT); ttmap=TT.grid(ti,0,0,32,24); print('title tiles',len(TT.l)); assert '--draft' in sys.argv or len(TT.l)<=448
sl_=D[:,SPAL].copy(); sl_[:,0]=1e9; sl_=sl_.argmin(1)
sb=b''.join(planar(np.where(m,sl_[code(r)],0).astype(np.uint8)) for r,m in SPX)

# ---------------------------------------------------------------- write
used=sorted(set(span)|set(range(GLOBAL))); tpos={i:k for k,i in enumerate(used)}      # drop tiles that were merged away
tb=b''.join(planar(T.l[i]) for i in used); tt=b''.join(planar(q) for q in TT.l); print('tile bytes',len(tb))
if '--draft' in sys.argv: tb=tb[:31000]
assert len(tb)<=32768-1536
banks.append(tb[:16384].ljust(16384,b'\0')); banks.append((tb[16384:].ljust(16384-1536,b'\0')+sb).ljust(16384,b'\0'))  # 21,22
banks.append((struct.pack('<768H',*[idx(v)|fl(v) for v in ttmap])+tt).ljust(16384,b'\0'))                           # 23
# ---- everything else about the table sits in one 16 KB data bank at fixed addresses,
# so the same code runs both tables by switching banks
off=[];pool=[]
for o in obs: off.append(len(pool)); pool+=o[5]+o[6]
init=list(range(NSL))
for m in slots: init[slot[m[-1]]]=tpos[m[-1]]
stream={}
for nm,l in (('sd',down),('su',up)):
    of=[0]; fr_=[]; to=[]
    for r in l:
        for i in r: fr_.append(tpos[i]); to.append(slot[i])
        of.append(len(fr_))
    stream[nm]=(of,fr_,to)
def flash(p): 
    r_,g_,b_=p&3,p>>2&3,p>>4&3; return min(3,r_+1)|min(3,g_+1)<<2|min(3,b_+1)<<4
SN_=[storm(p) for p in PAL]; SF=[p if i in(0,15) else flash(p) for i,p in enumerate(SN_)]
SSN=[p if i in(0,1,15) or i<10 and p in F1 else storm(p) for i,p in enumerate(SPAL)]; SSF=[flash(q) if q!=p else q for p,q in zip(SPAL,SSN)]
TF=[p if i in(0,15) else flash(p) if (p>>4)>0 and (p>>2&3)<2 else p for i,p in enumerate(TP)]
U8,U16='unsigned char','unsigned int'
tv=lambda v:idx(v)|fl(v)
PXY=[([round(p[0]) for p in q],[round(p[1]) for p in q]) for q in PATHS]
if MIRROR_RAMPS: PXY[1]=([175-x for x in PXY[0][0]],PXY[0][1])      # exact mirror, as the table was tuned
FIELDS=[('table_map',U16,1344,tmap),('obj_pool',U16,1100,pool),('obj_off',U16,40,off)]+[(n,U8,40,[o[i+1] for o in obs]) for i,n in enumerate(('obj_x','obj_y','obj_w','obj_h'))]
FIELDS+=[('tile_init',U16,400,init)]
for nm in ('sd','su'):
    of,fr_,to=stream[nm]; FIELDS+=[(nm+'_off',U16,57,of),(nm+'_src',U16,340,fr_),(nm+'_dst',U16,340,to)]
FIELDS+=[('flipL_map',U16,125,sum(flt,[])),('flipR_map',U16,125,sum(flr,[])),('flipU_map',U16,125,sum(flu,[]))]
for k in (0,1): FIELDS+=[('path%d_x'%k,U8,240,PXY[k][0]),('path%d_y'%k,U16,240,PXY[k][1])]
FIELDS+=[('path_n',U8,2,[len(p) for p in PATHS]),('n_slot',U16,1,[NSL]),('upper',U8,6,[1,UPPER[2]=='right',UPPER[0],UPPER[1],UC,UW] if UPPER else [0]*6),('t_hr',U16,1,[tv(HR)]),('bar_tiles',U16,9,[tv(v) for v in vb]),('dig_tiles',U16,20,[tv(v) for q in dg for v in q])]
FIELDS+=[(n,U8,16,p) for n,p in (('pal_bg',PAL),('pal_spr',SPAL),('pal_storm',SN_),('pal_sstorm',SSN),('pal_flash',SF),('pal_sflash',SSF))]
data=bytearray(); h='#ifndef TABLES_H\n#define TABLES_H\n/* fixed addresses inside the current table\'s data bank (map it first) */\n'
for n,ty_,cap_,v in FIELDS:
    assert len(v)<=cap_,(n,len(v),cap_)
    h+='#define %s ((const %s*)0x%04X)\n'%(n,ty_,0x8000+len(data)); v=list(v)+[0]*(cap_-len(v)); data+=struct.pack('<%d%s'%(cap_,'B' if ty_==U8 else 'H'),*v)
print('data bank',len(data)); assert len(data)<=16384 and max(len(p) for p in PATHS)<=240
for i,o in enumerate(obs): h+='#define O_%s %d\n'%(o[0],i)
h+='#define N_OBJ %d\n/* title bank */\n#define title_map 0x8000\n#define title_gfx 0x8600\n#define TITLE_META 0xBFC0\n#endif\n'%len(obs)
if '--draft' in sys.argv: tt=tt[:14000]
assert len(tt)+1536<=16384-64
tb_=bytearray((struct.pack('<768H',*[tv(v) for v in ttmap])+tt).ljust(16384,b'\0'))
tb_[0x3FC0:]=bytes(TP+TS+TF)+struct.pack('<H',len(tt))+bytes(14)      # palettes and size
banks[-1]=bytes(tb_); banks.append(bytes(data).ljust(16384,b'\0')); assert len(banks)==18
open(OUT+'/table%02d.bin'%TB,'wb').write(b''.join(banks))               # 7 object, 7 angle, 2 tiles, title, data
hp=OUT+'/tables.h'
if TB==1: open(hp,'w').write(h)
else: assert open(hp).read()==h,'tables disagree about the data layout'
if TB==1:
    sg=lambda v:max(-127,min(127,round(v*127)))
    open(OUT+'/trig.c','w').write(''.join('const signed char %s[256]={%s};\n'%(n,','.join(str(sg(f(i*math.pi/128))) for i in range(256))) for n,f in (('cosq',math.cos),('sinq',math.sin))))
if '--preview' in sys.argv or '--draft' in sys.argv:
    os.makedirs('shots',exist_ok=True)
    def back(im,p0,p1):
        c_=code(im); o=np.zeros_like(c_)
        for y in range(0,c_.shape[0],8):
            for x in range(0,c_.shape[1],8):
                q=c_[y:y+8,x:x+8]; e=[D[:,p].min(1)[q].sum() for p in (p0,p1)]; p=(p0,p1)[int(e[1]<e[0])]; o[y:y+8,x:x+8]=np.array(p)[D[:,p].argmin(1)][q]
        return (MC[o]*85).astype(np.uint8)
    a=im0.copy(); a[376:416,48:88]=flips0[0][376:416,48:88]; a[376:416,88:128]=mirror_im(flips0[0])[376:416,88:128]
    q=im1.copy(); f8=flip_art(im1,16); q[376:416,48:88]=f8[376:416,48:88]
    co=np.repeat(np.where(hit,(ang//2)+60,0).astype(np.uint8)[...,None],3,2)
    sh_=np.zeros((448,192*3+256,3),np.uint8); sh_[:,:192]=back(a,PAL,SPAL); sh_[:,192:384]=back(q,PAL,SPAL); sh_[:,384:576]=co; sh_[:192,576:]=back(ti,TP,TS)
    for k,(r,m) in enumerate(SPX): 
        y=200+(k%2)*8; x=580+(k//2)*9; sh_[y:y+8,x:x+8]=np.where(m[...,None],r*85,40)
    def comp(g_,w):
        o=np.zeros((len(g_)//w*8,w*8,3))
        for i,v in enumerate(g_):
            t_=prgb[1 if v&PB else 0][T.l[idx(v)]]; t_=t_[:,::-1] if v&FX else t_; t_=t_[::-1] if v&FY else t_; o[i//w*8:i//w*8+8,i%w*8:i%w*8+8]=t_
        return (o*85).astype(np.uint8)
    sh_[:,:192]=comp(raw_t,24)
    for k_,g_ in enumerate(raw_f): sh_[400:440,580+k_*42:620+k_*42]=comp(g_,5)
    for k_,g_ in enumerate(flu): sh_[350:390,580+k_*42:620+k_*42]=(comp([T_ for T_ in raw_u[k_]],5))
    Image.fromarray(sh_).resize((1664,896),0).save('shots/a%d.png'%TB)
    # preview/TABLE.png: the finished table, then the same with walls, sensors and ramp paths marked
    from PIL import ImageDraw
    os.makedirs('preview',exist_ok=True); S_=3
    L=Image.fromarray(sh_[:,:192]).resize((192*S_,448*S_),0); Rr=L.copy().convert('RGB'); ov=np.array(Rr).astype(float)*.45
    wall=np.kron(sd<0,np.ones((S_,S_),bool)); ov[wall]=ov[wall]*.5+np.array([120,120,120]); dy_w=np.kron(dd<0,np.ones((S_,S_),bool)); ov[dy_w]=[255,160,0]
    Rr=Image.fromarray(np.clip(ov,0,255).astype(np.uint8)); dr_=ImageDraw.Draw(Rr)
    for p_,c_ in zip(PATHS,('#ff5050','#50a0ff')): dr_.line([(a*S_,b*S_) for a,b in p_],fill=c_,width=3)
    for k_,a in LAY.sensor:
        dr_.rectangle((a[0]*S_,a[2]*S_,a[1]*S_+S_-1,a[3]*S_+S_-1),outline='#40ff40'); dr_.text((a[0]*S_+3,a[2]*S_+1),k_,fill='#ffffff')
    for y in range(0,448,32): dr_.text((2,y*S_),str(y),fill='#ffff60'); dr_.line((0,y*S_,8,y*S_),fill='#ffff60')
    for x in range(0,192,32): dr_.text((x*S_+2,448*S_-12),str(x),fill='#ffff60')
    out_=Image.new('RGB',(192*S_*2+12,448*S_)); out_.paste(L,(0,0)); out_.paste(Rr,(192*S_+12,0)); out_.save('preview/%s.png'%os.path.basename(DIR)); print('wrote preview/%s.png'%os.path.basename(DIR))
