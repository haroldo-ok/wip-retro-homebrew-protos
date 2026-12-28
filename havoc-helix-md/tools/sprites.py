"""cars, effects, sky objects: 3D models with smooth lighting, quantised to the two sprite palettes"""
import numpy as np,struct
from rast import Mesh,render_rgb,look
from palfit import LV
_M=Mesh
class Mesh(_M):
    def quad(s,a,b,c,d,col):s.t+=[(*a,*b,*c),(*a,*c,*d)];s.c+=[col,col]
    def box(s,c,sz,cols,ax=None):_M.box(s,c,sz,(cols[0],(cols[1],cols[1]),cols[2]),ax)
# palette levels (r,g,b 0..7)
P2=[(0,0,0),(0,0,1),(1,1,2),(3,3,4),(5,5,5),(7,7,7),(2,0,1),(4,0,1),(7,1,1),(7,3,0),(7,5,0),(7,7,3),(4,2,1),(1,1,4),(0,5,6),(1,6,2)]
P3=[(0,0,0),(0,0,1),(1,1,2),(3,3,4),(5,5,6),(7,7,7),(1,1,3),(1,2,5),(2,4,7),(4,6,7),(3,0,3),(6,1,5),(1,3,1),(2,5,2),(5,7,3),(7,1,1)]
PR=[LV[np.array(P2)],LV[np.array(P3)]]
def hexc(h):return tuple(int(h[i:i+2],16) for i in(0,2,4))
BLK,DG,MG,LG,WH=map(hexc,('101020','2c2c40','707088','b4b4b8','ffffff'))
RED,DRED,ORG,YEL,LYEL=map(hexc,('ff2424','900020','ff7000','ffb800','ffff70'))
BLU,DBLU,SKYB,LCY,CYA=map(hexc,('2448b8','242470','4898ff','98dcff','0098b8'))
MAG,DMAG,GRN,DGRN,LGRN=map(hexc,('dc28b8','700070','48b848','246c24','b8ff70'))
GL=hexc('182048');GLH=hexc('90d0f0')
def quant(o,pal,cov=.5):
    d=((o[...,None,:3]-PR[pal][1:])**2*np.array([2,3,1.4])).sum(-1);q=d.argmin(-1)+1;q[o[...,3]<cov]=0;return q.astype(np.uint8)
def frus(m,z0,z1,y0,y1,bw,tw,tz0,tz1,top,side,rear,front=None,cx=0,twx=0):
    b=[(cx-bw,y0,z0),(cx+bw,y0,z0),(cx+bw,y0,z1),(cx-bw,y0,z1)];t=[(cx-tw,y1,tz0),(cx+tw,y1,tz0),(cx+tw,y1,tz1),(cx-tw,y1,tz1)]
    m.quad(*t,top);m.quad(b[0],b[1],t[1],t[0],rear);m.quad(b[2],b[3],t[3],t[2],front if front is not None else rear);m.quad(b[3],b[0],t[0],t[3],side);m.quad(b[1],b[2],t[2],t[1],side)
def wheel(m,x,z,w,r,hub=LG):
    k=12;P=[(np.cos(2*np.pi*(i+.5)/k)*r,np.sin(2*np.pi*(i+.5)/k)*r) for i in range(k)]
    for s in(-1,1):
        X=x+s*w/2
        for i in range(k):a,b=P[i],P[(i+1)%k];m.tri((X,r,z),(X,r+a[1],z+a[0]),(X,r+b[1],z+b[0]),BLK);m.tri((X+s*.03,r,z),(X+s*.03,r+a[1]*.6,z+a[0]*.6),(X+s*.03,r+b[1]*.6,z+b[0]*.6),hub if i%2 else MG)
    for i in range(k):
        a,b=P[i],P[(i+1)%k];m.quad((x-w/2,r+a[1],z+a[0]),(x+w/2,r+a[1],z+a[0]),(x+w/2,r+b[1],z+b[0]),(x-w/2,r+b[1],z+b[0]),BLK if i%2 else DG)
def car(kind,L,D,A=WH):
    m=Mesh();S=(16,16,32)
    k=14
    for i in range(k):  # soft contact shadow
        a,b=2*np.pi*i/k,2*np.pi*(i+1)/k;m.tri((0,.02,0),(1.15*np.cos(a),.02,1.55*np.sin(a)),(1.15*np.cos(b),.02,1.55*np.sin(b)),S)
    if kind==0:   # MANTIS: open-wheel wedge, twin-boom wing
        for s in(-1,1):wheel(m,s*.80,-.85,.46,.44,YEL);wheel(m,s*.76,.95,.34,.34,YEL);m.box((s*.45,.42,.95),(.5,.07,.09),(MG,MG,MG));m.box((s*.5,.45,-.85),(.5,.08,.12),(MG,MG,MG))
        frus(m,-1.25,1.55,.18,.62,.52,.36,-1.1,.6,L,D,DG);frus(m,.5,1.6,.42,.6,.18,.12,.5,1.2,A,L,L)
        frus(m,-.75,.35,.6,1.02,.34,.2,-.6,-.1,A,GL,DG,GLH);m.box((0,.98,-.28),(.26,.24,.26),(WH,LG,LG))
        for s in(-1,1):frus(m,-.8,.5,.2,.6,.24,.17,-.68,.3,L,D,DG,cx=s*.6);m.box((s*.6,.95,-1.25),(.08,.85,.34),(D,D,D));m.box((s*.95,1.38,-1.3),(.06,.34,.56),(A,A,A))
        m.box((0,1.36,-1.3),(1.86,.08,.46),(L,D,A));m.box((0,1.5,-1.42),(1.86,.06,.2),(A,A,A))
        for s in(-1,1):m.box((s*.22,.42,-1.24),(.2,.2,.16),(DG,DG,ORG))
        m.box((0,.24,-1.27),(.9,.12,.06),(RED,RED,RED));m.box((0,.2,1.55),(1.5,.06,.3),(L,D,A))
    elif kind==1: # ANVIL: slab-sided hauler, roll cage, stacks
        for s in(-1,1):wheel(m,s*.82,-.8,.42,.48);wheel(m,s*.82,.85,.42,.48);m.box((s*.82,.98,-.8),(.46,.08,1.02),(D,D,D));m.box((s*.82,.98,.85),(.46,.08,1.02),(D,D,D))
        frus(m,-1.38,1.4,.3,.86,.78,.72,-1.32,1.2,L,D,D);frus(m,-.3,.8,.86,1.5,.68,.5,-.2,.4,L,GL,GL,GLH);m.box((0,.88,1.),(.4,.08,.7),(A,A,A));m.box((0,1.52,.1),(.4,.05,.62),(A,A,A))
        m.box((0,1.18,-.31),(1.0,.36,.04),(GL,GL,GL));m.box((0,.88,-.85),(1.2,.05,.8),(DG,DG,DG))
        for s in(-1,1):m.box((s*.6,1.3,-.46),(.17,1.0,.17),(WH,LG,LG));m.box((s*.6,1.82,-.46),(.19,.08,.19),(BLK,DG,DG));m.box((s*.62,.68,-1.4),(.26,.18,.06),(RED,RED,RED));m.box((s*.33,.68,-1.4),(.14,.18,.06),(LYEL,LYEL,LYEL));m.box((s*.52,1.1,-1.05),(.07,.5,.07),(LG,LG,LG))
        m.box((0,1.34,-1.05),(1.1,.07,.07),(LG,LG,LG));m.box((0,.36,-1.45),(1.6,.18,.12),(LG,MG,MG));m.box((0,.34,1.46),(1.6,.22,.12),(LG,MG,MG));m.box((0,.66,-1.39),(.42,.2,.04),(A,A,A))
    else:         # COMET: teardrop, centre fin, side turbines
        for s in(-1,1):
            wheel(m,s*.72,-.7,.34,.38,A);wheel(m,s*.66,.9,.3,.35,A)
            frus(m,-1.42,.4,.32,.84,.25,.17,-1.36,-.1,A,D,DG,cx=s*.74);m.box((s*.74,.57,-1.43),(.34,.34,.06),(DG,DG,DG));m.box((s*.74,.57,-1.46),(.22,.22,.06),(YEL,YEL,YEL));frus(m,.6,1.5,.2,.58,.2,.12,.7,1.,L,D,D,cx=s*.62)
        frus(m,-1.2,1.6,.18,.68,.56,.34,-1.,.6,L,D,D);m.box((0,.69,.2),(.22,.05,1.5),(A,A,A));frus(m,-.8,.55,.64,1.12,.36,.18,-.55,-.1,GLH,GL,GL,GLH)
        frus(m,-1.45,-.4,.7,1.66,.08,.04,-1.52,-1.15,A,D,A);m.box((0,.42,-1.23),(.66,.12,.06),(RED,RED,RED))
    return m
def lit(m,ry=0,elev=0,sun=(0,.86,-.5)):
    T=np.array(m.t,float).reshape(-1,3,3);c=np.array([x if isinstance(x,tuple) else (0,0,0) for x in m.c],float);n=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]);n/=np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None]
    ce=T.mean(1);d=ce-np.array([0,.55,0]);d[:,2]*=.6;n=np.where(((n*d).sum(1)<0)[:,None],-n,n)
    s=np.array(sun)/np.linalg.norm(sun);l=.52+.42*np.maximum(n@s,0)+.14*np.maximum(n[:,1],0)-.10*np.abs(n[:,0]);sp=np.maximum(n@(s+np.array([0,0,-1.]))/1.72,0)**14*.35
    return T,np.clip(c*l[:,None]*1.0+255*sp[:,None]*(c.max(1)>60)[:,None],0,255)
def shot(M,W,H,ax,ay,scale,yaw,elev,roll=0,ss=6,dist=8.6,selflit=False):
    T,C=lit(M) if not selflit else (np.array(M.t,float).reshape(-1,3,3),np.array(M.c,float))
    y=np.radians(yaw);R=np.array([[np.cos(y),0,-np.sin(y)],[0,1,0],[np.sin(y),0,np.cos(y)]]);T=(T.reshape(-1,3)@R).reshape(-1,9)
    e=np.radians(elev);cam=look((0,np.sin(e)*dist,-np.cos(e)*dist),(0,0,0))
    if roll:
        a=np.radians(roll);r,u=cam[3:6].copy(),cam[6:9].copy();cam[3:6]=r*np.cos(a)+u*np.sin(a);cam[6:9]=u*np.cos(a)-r*np.sin(a)
    return render_rgb(T,C.astype(np.uint8),cam,scale*dist,ax,ay,W,H,ss)
def boom(k,seed=3):
    rs=np.random.RandomState(seed);m=Mesh();r=[.6,1.0,1.3,1.45,1.5,1.5][k]
    for i in range([26,34,36,30,20,12][k]):
        v=rs.normal(size=3);v/=np.linalg.norm(v);v[1]=abs(v[1])*.95+.05;q=v*r*rs.uniform(.25,1)+np.array([0,.4+k*.09,0]);s=[.8,.85,.75,.6,.45,.32][k]*rs.uniform(.7,1.3)
        col=[[WH,LYEL,YEL],[LYEL,YEL,WH],[YEL,ORG,LYEL],[ORG,RED,DG],[RED,DG,MG],[DG,MG,DRED]][k][i%3];a=rs.normal(size=(4,3));a/=np.linalg.norm(a,axis=1)[:,None]
        p=[q+w*s for w in a]
        for t in((0,1,2),(0,2,3),(0,3,1),(1,2,3)):m.tri(*[p[j] for j in t],tuple(np.array(col)*[1,.86,.95,.75][t[0]+t[1]-1 if t[0]+t[1]<4 else 3]))
    return m
PLAYERS=[(0,GRN,DGRN,LGRN),(1,ORG,RED,LYEL),(2,WH,(190,205,250),(110,170,255))];PPAL=[1,0,1]
RIVALS=[(2,YEL,ORG,(255,40,30)),(0,YEL,ORG,DG),(1,(60,110,235),BLU,LCY),(0,MAG,DMAG,(255,90,220)),(2,LCY,SKYB,(0,150,190))]
GHOST=(2,WH,LCY,LCY);RPAL=[0,0,1,1,1]
SC=17.5;PW,PH=7,6
SCL=[1,.84,.69,.53,.44,.37,.30,.22,.17,.12];CEL=[(7,5),(6,4),(5,4),(4,3),(3,3),(3,2),(3,2),(2,2),(2,1),(1,1)]
HY=[-32,-24,-16,-8,0];ROLLS=[-32,-16,0,16,32];EL=[22,20,17,14,12,11,10,9,8,8]
def planar(t):t=t.reshape(8,8);return bytes(int(t[y,x])<<4|int(t[y,x+1]) for y in range(8) for x in range(0,8,2))
def blocks(w,h):
    return [(x,y,min(4,w-x),min(4,h-y)) for y in range(0,h,4) for x in range(0,w,4)]
def hw(o):
    """image -> tiles in hardware sprite order for blocks()"""
    H,W=o.shape;d=b''
    for x,y,w,h in blocks(W//8,H//8):
        for i in range(w):
            for j in range(h):d+=planar(o[(y+j)*8:(y+j)*8+8,(x+i)*8:(x+i)*8+8])
    return d
def rival_views(M,pal,sz,ghost=False):
    """order: roll 0 first half of yaws.. index = view as stored: for sz<3: 5 yaws (left half + straight). else 5 rolls x 5 yaws, mirrored pairs (r,y)->(-r,-y) resolved by the game"""
    w,h=CEL[sz];W,H=w*8,h*8;ay=H-(5 if sz<2 else 4 if sz<4 else 3 if sz<7 else 2);o=[]
    for r in(ROLLS if sz>=3 else [0]):
        for y in HY:
            q=quant(shot(M,W,H,W/2,ay-abs(r)*.07*SCL[sz],SC*SCL[sz],y,EL[sz],r),pal,.45)
            if ghost:yy,xx=np.indices(q.shape);q[(xx+yy)&1==1]=0
            o.append(q)
    return o
def player_views(M,pal):
    W,H=PW*8,PH*8;ay=H-6
    o=[quant(shot(M,W,H,W/2,ay,SC,y,22,r),pal) for y,r in((-20,-7),(-14,-5),(-8,-3),(-3,-1),(0,0))]
    return o+[quant(shot(M,W,H,W/2,ay-2,SC*.92,-20-40*k,24,(k%3-1)*9),pal) for k in range(1,9)]
if __name__=='__main__':
    from PIL import Image
    bg=(96,112,96);rows=[]
    def pic(q,p):c=PR[p].copy();c[0]=bg;return c[q].astype(np.uint8)
    for a,p in zip(PLAYERS,PPAL):rows.append(np.hstack([pic(x,p) for x in player_views(car(*a),p)]))
    Wd=rows[0].shape[1]
    for a,p in zip(RIVALS,RPAL):
        M=car(*a);x=[]
        for sz in range(10):
            v=rival_views(M,p,sz)[(12+2 if sz>=3 else 4)];z=np.zeros((48,v.shape[1]+2),np.uint8);z[48-v.shape[0]:,:v.shape[1]]=v;x.append(pic(z,p))
        for v in rival_views(M,p,0)[:4]+rival_views(M,p,3)[::4]:z=np.zeros((48,v.shape[1]+2),np.uint8);z[48-v.shape[0]:,:v.shape[1]]=v;x.append(pic(z,p))
        x=np.hstack(x)[:,:Wd];rows.append(np.pad(x,((0,0),(0,Wd-x.shape[1]),(0,0))))
    x=np.hstack([pic(quant(shot(boom(k),56,48,28,42,17,0,8),0),0) for k in range(6)]);rows.append(np.pad(x,((0,0),(0,Wd-x.shape[1]),(0,0))))
    big=np.hstack([pic(quant(shot(car(*a),144,96,72,70,40,30+180*(a[0]==1),20),p),p) for a,p in zip(PLAYERS,PPAL)]);rows.append(np.pad(big,((0,0),(0,Wd-big.shape[1]),(0,0))))
    im=Image.fromarray(np.vstack(rows));im.resize((im.width*2,im.height*2),0).save('../shots/cars.png')
