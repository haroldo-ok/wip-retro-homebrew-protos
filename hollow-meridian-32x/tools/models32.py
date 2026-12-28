"""Models added for the 32X version, and the baker that turns polygon models into real-time meshes:
closed parts get outward normals, hidden faces are dropped, and every one of 32 headings gets a
ready-sorted list of the faces that can be seen from it, so the console never sorts or tests depth."""
import numpy as np
import geo, models, models_md
from models_md import *
from geo import Mesh
NY=32
def talon():             # the player's own hover tank (chase view, hangar)
    m=Mesh()
    for s in(-1,1):
        m.loft([[(s*.75,-1.35,.18),(s*1.3,-1.25,.18),(s*1.36,.85,.18),(s*.8,1.45,.18)],[(s*.75,-1.25,.62),(s*1.16,-1.15,.55),(s*1.2,.7,.5),(s*.8,1.15,.52)]],(.52,.56,.68))
        m.box(s*1.03-.17,s*1.03+.17,-1.42,-1.3,.26,.48,CYA,1.0)
        m.tube((s*.17,.55,.98),(s*.15,1.75,.95),.085,.07,6,(.62,.64,.7));m.tube((s*.15,1.6,.95),(s*.15,1.8,.95),.11,.11,6,(1,.5,.12))
    m.loft([[(-.85,-1.2,.3),(.85,-1.2,.3),(.8,1.0,.3),(-.8,1.0,.3)],[(-.72,-1.05,.74),(.72,-1.05,.74),(.5,.62,.7),(-.5,.62,.7)]],(.22,.52,.80))
    m.loft([[(-.55,-.8,.74),(.55,-.8,.74),(.42,.55,.72),(-.42,.55,.72)],[(-.38,-.62,1.16),(.38,-.62,1.16),(.26,.22,1.12),(-.26,.22,1.12)]],(.90,.92,.96))
    m.box(-.2,.2,.2,.3,.86,1.04,(1,.8,.25),1.0);m.box(-.3,.3,-1.26,-1.06,.42,.64,(1,.35,.1),1.0)
    m.tube((.24,-.5,1.14),(.28,-.62,1.62),.03,.02,4,LGT)
    return m
def tempest():           # sector 4 guardian: twin-hulled gunship
    m=Mesh()
    m.loft([[(0,3.0,2.5)]*6,[(-.7,1.3,2.55),(-.35,1.3,2.1),(.35,1.3,2.1),(.7,1.3,2.55),(.3,1.3,3.05),(-.3,1.3,3.05)],[(-1.0,-1.2,2.6),(-.5,-1.2,1.9),(.5,-1.2,1.9),(1.0,-1.2,2.6),(.45,-1.2,3.4),(-.45,-1.2,3.4)],[(-.5,-2.3,2.7),(-.25,-2.3,2.35),(.25,-2.3,2.35),(.5,-2.3,2.7),(.25,-2.3,3.1),(-.25,-2.3,3.1)]],(.55,.2,.62))
    m.loft([[(-.24,1.5,2.95),(.24,1.5,2.95),(.3,.5,3.2),(-.3,.5,3.2)],[(-.1,1.2,3.15),(.1,1.2,3.15),(.14,.6,3.42),(-.14,.6,3.42)]],YEL,1.0)
    for s in(-1,1):
        m.loft([[(s*.6,.6,2.5),(s*.6,-1.3,2.5),(s*.6,-1.3,2.75),(s*.6,.6,2.65)],[(s*2.7,-.5,2.9),(s*2.7,-1.6,2.9),(s*2.7,-1.6,3.02),(s*2.7,-.5,3.0)]],LGT)
        m.prism(s*2.75,-1.0,1.9,3.5,.42,.3,6,(.36,.16,.44));m.prism(s*2.75,-1.0,1.55,1.9,.05,.38,6,CYA,1.0)
        m.tube((s*1.6,.1,2.45),(s*1.6,1.9,2.4),.2,.14,6,DRK);m.tube((s*1.6,1.85,2.4),(s*1.6,1.95,2.4),.1,.1,6,ORG,1.0)
        m.loft([[(s*.3,-1.4,3.1),(s*.3,-2.3,3.0),(s*.42,-2.3,3.0),(s*.42,-1.4,3.1)],[(s*.85,-2.2,4.6),(s*.85,-2.8,4.6),(s*.92,-2.8,4.6),(s*.92,-2.2,4.6)]],(.55,.2,.62))
    m.tube((0,-2.25,2.7),(0,-2.42,2.7),.34,.4,8,(1,.45,.1),1.0);m.tube((0,.7,2.05),(0,1.7,1.75),.24,.18,6,MID)
    return m
def stone():
    m=Mesh();m.prism(0,0,0,.34,.42,.17,5,(.9,.9,.9),dx=.06,rot=.4);return m
def ice():
    m=Mesh();m.prism(0,0,0,.75,.17,.01,4,(1,1,1),dx=.14);m.prism(.24,.05,0,.42,.13,.01,4,(.85,.9,.95),dx=.12);return m
def crate():
    m=Mesh();m.box(-.36,.36,-.25,.25,0,.36,(.8,.8,.8),t=.85);return m
def slab():
    m=Mesh();m.loft([[(-.45,-.22,0),(.45,-.22,0),(.45,.22,0),(-.45,.22,0)],[(-.35,-.18,.5),(.3,-.18,.22),(.3,.18,.22),(-.35,.18,.5)]],(.75,.75,.8));return m
def thorn():
    m=Mesh();m.prism(0,0,0,.7,.24,.01,3,(.75,.65,.75),dx=.1,rot=.3);return m
def shotp():             # the bolts are little solid darts as well
    m=Mesh();m.tube((0,-.5,.8),(0,.5,.8),.09,.02,4,CYA,1.0);return m
class PMesh(Mesh):
    def __init__(s): super().__init__();s.p=[];s.k=0;s.dep=0
    def _add(s,ps,col,em):
        q=[]
        for a in ps:
            a=np.array(a,float)
            if not q or np.linalg.norm(a-q[-1])>.004: q.append(a)
        if len(q)>1 and np.linalg.norm(q[0]-q[-1])<=.004: q.pop()
        if len(q)>=3: s.p.append((q,tuple(col),em,s.k if s.dep else -1))
    def tri(s,a,b,c,col,em=0): s._add([a,b,c],col,em)
    def quad(s,a,b,c,d,col,em=0):
        P=np.array([a,b,c,d],float);n=np.cross(P[2]-P[0],P[3]-P[1]);l=np.linalg.norm(n)
        if l>1e-9 and abs(np.dot(P[1]-P[0],n/l))<.035*np.sqrt(l)+.006: s._add([a,b,c,d],col,em)
        else: s._add([a,b,c],col,em);s._add([a,c,d],col,em)
    def fan(s,ps,col,em=0):
        ps=[np.array(q,float) for q in ps]
        while len(ps)>8: s._add(ps[:8],col,em);ps=[ps[0]]+ps[7:]
        s._add(ps,col,em)
    def loft(s,*a,**k): s.dep+=1;super().loft(*a,**k);s.dep-=1;s.k+=(s.dep==0)
    def ball(s,*a,**k): s.dep+=1;super().ball(*a,**k);s.dep-=1;s.k+=(s.dep==0)
def poly(fn,*a):
    old=[(q,q.Mesh) for q in(models,models_md)];g=globals();om=g['Mesh']
    for q,_ in old: q.Mesh=PMesh
    g['Mesh']=PMesh
    try: return fn(*a)
    finally:
        for q,o in old: q.Mesh=o
        g['Mesh']=om
def tris(ps): return [(p[0],p[i],p[i+1]) for p in ps for i in range(1,len(p)-1)]
def inside(pt,T,d=np.array([.3713,.5237,.7671])):
    a,b,c=T[:,0],T[:,1],T[:,2];e1,e2=b-a,c-a;h=np.cross(d,e2);det=(e1*h).sum(1);ok=np.abs(det)>1e-12;inv=np.where(ok,1/np.where(ok,det,1),0)
    s=pt-a;u=(s*h).sum(1)*inv;q=np.cross(s,e1);v=(q@d)*inv;t=(e2*q).sum(1)*inv
    return int((ok&(u>=0)&(v>=0)&(u+v<=1)&(t>1e-9)).sum())&1
def bake(mesh,views=((5.5,1.4),(9,3.),(30,1.6)),RES=170):
    """-> verts (n,3), faces [(vertex ids, material, normal, two-sided)], orders[NY]"""
    faces=[]
    comp={}
    for q,col,em,k in mesh.p: comp.setdefault(k,[]).append(q)
    CT={k:np.array(tris(v)) for k,v in comp.items()}
    for q,col,em,k in mesh.p:
        P=np.array(q);n=np.zeros(3)
        for i in range(len(P)): n+=np.cross(P[i],P[(i+1)%len(P)])
        l=np.linalg.norm(n)
        if l<1e-6: continue
        n/=l;c=P.mean(0)
        if k>=0:
            o1=inside(c+n*.002,CT[k]);o2=inside(c-n*.002,CT[k])
            if o1 and not o2: P=P[::-1];n=-n
        faces.append((P,(col,em),n,k<0))
    N=len(faces);ext=max(np.abs(f[0]).max() for f in faces);orders=[]
    used=np.zeros(N,bool)
    for y in range(NY):
        W=np.zeros((N,N));vis=np.zeros(N,bool);area=np.zeros(N)
        for dy in(-.42,0,.42):
            a=(y+dy)*2*np.pi/NY;ca,sa=np.cos(a),np.sin(a)
            for D,H in views:
                D=D+ext*.8;f=RES*.46*D/ext/1.15;L=[]
                for i,(P,_,n,two) in enumerate(faces):
                    X=P[:,0]*ca+P[:,1]*sa;Y=-P[:,0]*sa+P[:,1]*ca+D;Z=P[:,2]-H
                    sx=RES/2+f*X/Y;sy=RES/2-f*(Z-(ext*.35-H*.8))/Y
                    ar=((sx*np.roll(sy,-1)-np.roll(sx,-1)*sy).sum())
                    if not two and ar<=0: continue
                    if ar<0: sx,sy,Y=sx[::-1],sy[::-1],Y[::-1]
                    x0,x1=int(max(0,np.floor(sx.min()))),int(min(RES,np.ceil(sx.max())+1));y0,y1=int(max(0,np.floor(sy.min()))),int(min(RES,np.ceil(sy.max())+1))
                    if x1<=x0 or y1<=y0: continue
                    gx,gy=np.meshgrid(np.arange(x0,x1)+.5,np.arange(y0,y1)+.5);m=np.ones(gx.shape,bool)
                    for j in range(len(sx)):
                        k=(j+1)%len(sx);m&=(sx[k]-sx[j])*(gy-sy[j])-(sy[k]-sy[j])*(gx-sx[j])>=0
                    if not m.any(): continue
                    A=np.stack([sx,sy,np.ones(len(sx))],1);co=np.linalg.lstsq(A,1/Y,rcond=None)[0];iz=co[0]*gx+co[1]*gy+co[2]
                    py,px=np.where(m);L.append(np.stack([(py+y0)*RES+px+x0,np.full(len(py),i),-iz[m]],1))
                if not L: continue
                L=np.concatenate(L);o=np.lexsort((L[:,2],L[:,0]));L=L[o];pid=L[:,0].astype(int);fi=L[:,1].astype(int)
                first=np.r_[True,pid[1:]!=pid[:-1]];c=np.bincount(fi[first],minlength=N);area+=c;vis|=c>0
                same=~first[1:];d=np.abs(L[1:,2]-L[:-1,2])>2e-5;s2=same&d;np.add.at(W,(fi[1:][s2],fi[:-1][s2]),1)      # W[far,near]
        vis&=area>=2
        ids=list(np.where(vis)[0]);M=W[np.ix_(ids,ids)];M=np.maximum(M-M.T,0);left=list(range(len(ids)));out=[]
        while left:
            blk=M[np.ix_(left,left)].sum(0);b=int(np.argmin(blk));out.append(ids[left[b]]);left.pop(b)
        orders.append(out);used[out]=True
    re=-np.ones(N,int);re[used]=np.arange(used.sum());V=[];ix={};F=[]
    for i in np.where(used)[0]:
        P,mt,n,two=faces[i];v=[]
        for p in P:
            k=tuple(np.round(p*512).astype(int))
            if k not in ix: ix[k]=len(V);V.append(k)
            v.append(ix[k])
        F.append((v,mt,n,two))
    return np.array(V),F,[[int(re[i]) for i in o] for o in orders]
