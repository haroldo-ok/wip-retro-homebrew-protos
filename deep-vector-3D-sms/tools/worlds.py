"""Mirror-symmetric polygon tunnels. Units: half width 2.0, half height 1.25. Segment = 4.0 long, 5 frames."""
import numpy as np
from mesh import *
HW,HH,SEG,NP=2.0,1.25,4.0,6
FOC,EYE,ZS=128.,.11,2.6
def rq(m,a,b,z0,z1,col,**k):  # longitudinal strip from 2D pt a to b
    m.quad((a[0],a[1],z0),(b[0],b[1],z0),(b[0],b[1],z1),(a[0],a[1],z1),col,**k)
def w1():
    m=Mesh(); S=(.42,.52,.72);D=(.2,.27,.42);O=(1,.55,.1)
    pr=[(0,-HH),(1.1,-HH),(1.1,-HH+.1),(1.45,-HH+.1),(HW,-.7),(HW,.5),(1.4,HH),(0,HH)]
    cs=[(.34,.4,.55),D,D,S,(.36,.45,.66),S,D]
    for i in range(7): rq(m,pr[i],pr[i+1],0,SEG,cs[i])
    m.box((1.93,-.12,0),(2.1,.02,SEG),(1,.6,.15),emis=1)          # light strip
    m.lathe([(0,.13),(SEG,.13)],(.55,.6,.72),10,at=(1.72,-.62,0),spec=.6)  # pipe
    m.box((.0,1.12,0),(.12,HH,SEG),(.25,.3,.42))
    # portal rib
    q=[(HW,-.75),(HW,.52),(1.4,HH)]
    z=1.8
    m.box((1.78,-HH,z),(HW+.1,HH,z+.45),(.62,.68,.8),spec=.5)
    m.box((0,1.05,z),(HW,HH+.1,z+.45),(.62,.68,.8),spec=.5)
    m.box((0,-HH-.1,z),(1.1,-HH+.05,z+.45),(.52,.58,.7))
    m.box((1.35,.95,z-.02),(1.6,1.06,z+.2),(1,.25,.12),emis=1)
    return mirror(m.arr())
def w2():
    m=Mesh(); R=(.62,.3,.2);D=(.34,.16,.14);L=(1,.62,.08)
    pr=[(0,-HH-.1),(.55,-HH-.1),(.55,-HH+.12),(1.25,-HH+.12),(HW,-.5),(HW,.5),(1.25,HH),(.5,HH),(.5,HH+.12),(0,HH+.12)]
    cs=[L,D,R,(.5,.2,.14),R,(.5,.2,.14),D,D,(.2,.08,.1)]
    for i in range(9): rq(m,pr[i],pr[i+1],0,SEG,cs[i],emis=1 if i==0 else 0)
    m.lathe([(0,.16),(SEG,.16)],(.66,.42,.3),10,at=(1.15,1.02,0),spec=.7)
    # octagonal rib
    o=[(.5,-HH+.0),(1.2,-HH),(HW,-.5),(HW,.5),(1.2,HH),(0,HH)]; i_=[(.5,-HH+.2),(1.1,-HH+.2),(1.75,-.42),(1.75,.42),(1.1,HH-.22),(0,HH-.22)]
    z=1.8;w=.5;C=(.80,.36,.16)
    for a in range(5):
        A,B,c,d=o[a],o[a+1],i_[a+1],i_[a]
        m.quad((*A,z),(*B,z),(*c,z),(*d,z),C,spec=.4)
        m.quad((*d,z),(*c,z),(*c,z+w),(*d,z+w),C,spec=.4)
    m.box((1.7,-.12,z-.05),(1.78,.12,z+.1),(1,.75,.2),emis=1)
    m.box((0,-HH-.02,z),(.55,-HH+.08,z+.3),(.5,.3,.24))
    return mirror(m.arr())
def w3():
    m=Mesh(); rng=np.random.RandomState(4)
    nu,nz=9,4; an=np.linspace(-np.pi/2,np.pi/2,nu)
    P=np.zeros((nz+1,nu,3))
    for j in range(nz):
        for i in range(nu):
            c,s=np.cos(an[i]),np.sin(an[i]); sq=1/max(abs(c)**4+abs(s)**4,1e-9)**.25
            r=1+(rng.rand()-.5)*.2
            P[j,i]=[max(0,c*sq*HW*r) if 0<i<nu-1 else 0,s*sq*HH*r,j*SEG/nz]
    P[nz]=P[0]+[0,0,SEG]
    for j in range(nz):
        for i in range(nu-1):
            c=np.array((.42,.26,.66))*(.75+.5*rng.rand())
            m.quad(P[j,i],P[j,i+1],P[j+1,i+1],P[j+1,i],c,spec=.1)
    T=(.25,.95,.9)
    for b,t,r in [((1.5,-1.2,1.8),(1.15,-.5,1.5),.17),((1.7,-1.1,2.1),(1.6,-.2,2.3),.2),((1.2,1.25,2.2),(1.0,.65,2.0),.16),((1.95,.4,2.0),(1.4,.25,1.7),.13)]:
        m.spike(b,t,r,T,5,emis=.35,spec=.9)
    return mirror(m.arr())
W=[w1,w2,w3]
ENV=[([.17,.18,.24],[.0,.0,.03],.0050),([.24,.17,.15],[.05,.0,.0],.0045),([.2,.17,.27],[.02,.0,.06],.0050)]
LIT=[[[0,.5,.2,.55,.58,.66,.05,0],[0,.9,8,.9,.85,.8,.09,1]],
     [[0,.4,.2,.6,.52,.45,.05,0],[0,-1.0,7,1.5,.7,.25,.12,1]],
     [[0,.4,.2,.62,.55,.72,.05,0],[0,.5,8,.6,.9,1.0,.1,1]]]
OB=['low','high','pillar','sides','mid']
RECT={'low':[(0,-1.3,2.1,0)],'high':[(0,0,2.1,1.35)],'pillar':[(0,-1.3,.65,1.35)],'sides':[(.75,-1.3,2.1,1.35)],'mid':[(0,-.35,2.1,.35)]}
def obstacle(w,kind):
    m=Mesh(); z0,z1=0,.5
    for x0,y0,x1,y1 in RECT[kind]:
        if w==0:
            Y,K=(1,.72,.1),(.16,.16,.2)
            m.box((x0,y0,z0),(x1,y1,z1),(.55,.56,.62),spec=.4)
            # hazard frame + stripes standing proud of the slab
            e=.14; vert=(kind in('pillar','sides'))
            if vert:
                ex=x1-e if kind=='pillar' else x0
                for i in range(9):
                    y=-1.25+i*.29; m.box((ex,y,z0-.05),(ex+e,y+.29,z1),Y if i%2 else K,emis=.25 if i%2 else 0)
                bx=(0,.4) if kind=='pillar' else (1.05,1.9)
                for i in range(3): m.box((bx[0],-.85+i*.68,z0-.06),(bx[1],-.5+i*.68,z0),(.72,.2,.12),emis=.2)
            else:
                for ey in ([y1-e] if kind=='low' else [y0] if kind=='high' else [y0,y1-e]):
                    for i in range(-1,7):
                        x=i*.3+.15
                        if i==-1: m.box((0,ey,z0-.05),(.15,ey+e,z1),K)
                        else: m.box((x,ey,z0-.05),(min(x+.3,2.1),ey+e,z1),Y if i%2==0 else K,emis=.25 if i%2==0 else 0)
                yc=(max(y0,-1.25)+min(y1,1.25))/2
                h=.2 if kind!='mid' else .08
                for i in range(2): m.box((.3+i*.8,yc-h,z0-.06),(.85+i*.8,yc+h,z0),(.72,.2,.12),emis=.2)
        elif w==1:
            C,B=(.25,.75,.8),(.2,.3,.36)
            n=4 if kind in('low','high') else 2
            if kind in('low','high','mid'):
                a,b=max(y0,-1.25),min(y1,1.25)
                for i in range(n):
                    y=a+(b-a)*(i+.5)/n; m.lathe([(0,(b-a)/n*.42),(2.1,(b-a)/n*.42)],C,12,axis=0,at=(0,y,.25),spec=.8)
                for x in (.0,.95): m.box((x if x else -.01,a,z0-.1),(x+.16,b,z1),B,spec=.3)
                ey=[b-.05] if kind=='low' else [a-.03] if kind=='high' else [a-.03,b-.05]
                for q in ey: m.box((0,q,z0-.12),(2.1,q+.08,z1),(.75,1,.95),emis=.8)
            else:
                for i in range(3 if kind=='sides' else 2):
                    x=x0+(.2+i*.42 if kind=='sides' else .17+i*.33); m.lathe([(-1.35,.16),(1.35,.16)],C,12,axis=1,at=(x,0,.25),spec=.8)
                for y in (-.7,.55): m.box((x0,y,z0-.1),(x1,y+.18,z1),B,spec=.3)
                ex=x1-.05 if kind=='pillar' else x0-.03
                m.box((ex,-1.3,z0-.12),(ex+.08,1.3,z1),(.75,1,.95),emis=.8)
        else:
            C=(1,.42,.5)
            a,b=max(y0,-1.25),min(y1,1.25); rng=np.random.RandomState(7)
            m.box((x0,a+(.12 if kind!='low' else 0),z0+.1),(x1,b-.12,z1),(.7,.18,.4),emis=.15,spec=.5)
            if kind in('low','high','mid'):
                for i in range(7):
                    x=.15+i*.3; c=np.array(C)*(.75+.35*rng.rand())
                    if kind in('low','mid'): m.spike((x,b-.45,z0+.1),(x,b+.04,z0+.1),.24,c,5,emis=.3,spec=.8)
                    if kind in('high','mid'): m.spike((x,a+.45,z0+.1),(x,a-.04,z0+.1),.24,c,5,emis=.3,spec=.8)
                    if kind!='mid': m.spike((x+.1,(a+b)/2,z0+.2),(x,(a+b)/2+.05,z0-.25),.2,c*.8,5,emis=.2,spec=.8)
            else:
                for i in range(7):
                    y=-1.1+i*.36; c=np.array(C)*(.75+.35*rng.rand())
                    if kind=='pillar': m.spike((.25,y,z0+.1),(.7,y,z0+.1),.24,c,5,emis=.3,spec=.8); m.spike((.1,y+.15,z0+.2),(.0,y+.15,z0-.25),.2,c*.8,5,emis=.2,spec=.8)
                    else: m.spike((1.2,y,z0+.1),(.71,y,z0+.1),.24,c,5,emis=.3,spec=.8); m.spike((1.45,y+.15,z0+.2),(1.4,y+.15,z0-.25),.2,c*.8,5,emis=.2,spec=.8)
    a=mirror(m.arr()); a[:,21]=np.minimum(1,a[:,21]+[.18,.22,.3][w]); return a
# Obstacle plane sits at the rib of a segment. Clip: 6 segments => 30 frames, obstacle z starts at OZ0.
OZ0=22.6; CLIP=36
def frame(w,kind,i,eye=-1,ss=3):
    cz=(i%NP)*SEG/NP-2.0
    seg=W[w]()
    t=[shift(seg,dz=k*SEG) for k in range(-1,9)]
    if kind:
        oz=OZ0-i*SEG/NP
        if oz>(-1 if kind=='sides' else 2.0): t.append(shift(obstacle(w,kind),dz=cz+oz))
    t=np.concatenate(t)
    ex=eye*EYE; sh=eye*FOC*EYE/ZS     # off-axis stereo pair
    a,f,d=ENV[w]
    return render(t,256,144,[ex,0,cz,FOC,sh,128,72],LIT[w],a+f+[d],ss)[...,:3]*1.3
if __name__=='__main__':
    import multiprocessing as mp, sys
    jobs=[(w,k,i) for w in range(3) for k in [None]+OB for i in range(CLIP if k else NP)]
    def go(j): return (frame(*j).clip(0,1)*255+.5).astype(np.uint8)
    with mp.get_context('fork').Pool(2) as P: r=P.map(go,jobs,chunksize=4)
    np.savez('cache/frames.npz',jobs=np.array([(w,OB.index(k)+1 if k else 0,i) for w,k,i in jobs]),px=np.array(r))
