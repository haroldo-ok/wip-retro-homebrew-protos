import numpy as np, ctypes, os, math
L=ctypes.CDLL(os.path.dirname(os.path.abspath(__file__))+'/rend.so')
F=lambda a:np.ascontiguousarray(a,np.float32).ctypes.data_as(ctypes.POINTER(ctypes.c_float))
cf=ctypes.c_float
class Mesh:
    def __init__(s): s.p=[];s.n=[];s.c=[];s.e=[];s.lights=[]
    def tris(s,p,n,c,e=None):
        p=np.asarray(p,np.float32).reshape(-1,3,3)
        if n is None:
            n=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]);n/=np.linalg.norm(n,axis=1,keepdims=True)+1e-9;n=np.repeat(n[:,None],3,1)
        c=np.asarray(c,np.float32); c=np.broadcast_to(c if c.ndim>1 else c[None,None],p.shape)
        e=np.zeros(3) if e is None else np.asarray(e,np.float32)
        s.p.append(p);s.n.append(np.asarray(n,np.float32).reshape(-1,3,3));s.c.append(c.copy());s.e.append(np.broadcast_to(e,p.shape).copy())
    def quad(s,a,b,c,d,col,em=None,t=.7):
        a,b,c,d=[np.asarray(v,float) for v in(a,b,c,d)]
        nu=max(1,int(math.ceil(max(np.linalg.norm(b-a),np.linalg.norm(c-d))/t)));nv=max(1,int(math.ceil(max(np.linalg.norm(d-a),np.linalg.norm(c-b))/t)))
        u=np.linspace(0,1,nu+1)[None,:,None];v=np.linspace(0,1,nv+1)[:,None,None]
        g=(a*(1-u)+b*u)*(1-v)+(d*(1-u)+c*u)*v
        A,B,C,D=g[:-1,:-1],g[:-1,1:],g[1:,1:],g[1:,:-1]
        s.tris(np.stack([A,B,C,A,C,D],2).reshape(-1,3,3),None,col,em)
    def box(s,x0,x1,y0,y1,z0,z1,col,top=None,em=None,t=.7,bev=0,bottom=False):
        top=col if top is None else top;b=bev
        Q=lambda *a,**k:s.quad(*a,em=em,t=t,**k)
        Q((x0+b,y1,z0+b),(x0+b,y1,z1-b),(x1-b,y1,z1-b),(x1-b,y1,z0+b),col=top)
        yt=y1-b
        if b:
            Q((x0,yt,z0),(x0+b,y1,z0+b),(x1-b,y1,z0+b),(x1,yt,z0),col=top)
            Q((x1,yt,z0),(x1-b,y1,z0+b),(x1-b,y1,z1-b),(x1,yt,z1),col=top)
            Q((x0,yt,z1),(x0+b,y1,z1-b),(x0+b,y1,z0+b),(x0,yt,z0),col=top)
        Q((x0,y0,z0),(x0,yt,z0),(x1,yt,z0),(x1,y0,z0),col=col)
        Q((x1,y0,z0),(x1,yt,z0),(x1,yt,z1),(x1,y0,z1),col=col)
        Q((x0,y0,z1),(x0,yt,z1),(x0,yt,z0),(x0,y0,z0),col=col)
        if bottom: Q((x0,y0,z1),(x0,y0,z0),(x1,y0,z0),(x1,y0,z1),col=col)
    def lathe(s,base,prof,col,n=8,em=None,ax=1,smooth=False,cols=None,rot=0,t=9):
        # prof: [(r,h)...] around axis (0=x,1=y,2=z)
        a=np.linspace(0,2*np.pi,n+1)+rot
        def pt(r,h,k):
            q=[0,0,0];o=[(1,2),(2,0),(0,1)][ax];q[ax]=h;q[o[0]]=r*math.cos(a[k]);q[o[1]]=r*math.sin(a[k]);return np.array(q)+base
        for i in range(len(prof)-1):
            (r0,h0),(r1,h1)=prof[i],prof[i+1];cc=cols[i] if cols else col
            for k in range(n):
                A,B,C,D=pt(r0,h0,k),pt(r1,h1,k),pt(r1,h1,k+1),pt(r0,h0,k+1)
                T=[]
                if r0>1e-6: T.append((A,B,D)) 
                if r1>1e-6: T.append((D,B,C) if r0>1e-6 else (A,B,C))
                if T: s.orient(np.array(T),base,ax,cc,em)
    def orient(s,T,base,ax,col,em):
        n=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]);c=T.mean(1)-np.asarray(base);c[:,ax]=0
        # outward by radial test (falls back to axis for caps)
        d=(n*c).sum(1);d=np.where(np.abs(d)<1e-7,n[:,ax]*(1 if ax!=2 else -1),d)
        T=T.copy();f=d<-1e-9;T[f]=T[f][:,[0,2,1]];s.tris(T,None,col,em)
    def spike(s,base,tip,r,col,n=5,em=None,rng=None,mid=.35):
        base=np.asarray(base,float);tip=np.asarray(tip,float);d=tip-base;L_=np.linalg.norm(d);d/=L_
        u=np.cross(d,(0.3,.1,1));u/=np.linalg.norm(u);v=np.cross(d,u);ph=rng.random()*6 if rng is not None else 0
        ring=lambda q,rr:[q+rr*(u*math.cos(ph+k*2*math.pi/n)+v*math.sin(ph+k*2*math.pi/n)) for k in range(n)]
        A=ring(base,r*.7);B=ring(base+d*L_*mid,r);T=[]
        for k in range(n):
            j=(k+1)%n;T+=[(A[k],A[j],B[j]),(A[k],B[j],B[k]),(B[k],B[j],tip)]
        T=np.array(T);c=T.mean(1)-(base+tip)/2;nn=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]);f=(nn*c).sum(1)<0;T[f]=T[f][:,[0,2,1]];s.tris(T,None,col,em)
    def ellipsoid(s,c,r,col,R=None,nu=14,nv=10,em=None,colf=None,cut=None):
        th=np.linspace(0,np.pi,nv+1);ph=np.linspace(0,2*np.pi,nu+1)
        d=np.stack([np.sin(th)[:,None]*np.cos(ph),np.cos(th)[:,None]*np.ones(nu+1),np.sin(th)[:,None]*np.sin(ph)],-1)
        r=np.asarray(r,float);p=d*r;n=d/r;n/=np.linalg.norm(n,axis=-1,keepdims=True)
        R=np.eye(3) if R is None else R
        loc=p;p=p@R.T+np.asarray(c);n=n@R.T
        f=lambda g:np.concatenate([np.stack([g[:-1,:-1],g[:-1,1:],g[1:,1:]],2),np.stack([g[:-1,:-1],g[1:,1:],g[1:,:-1]],2)]).reshape(-1,3,3)
        D=f(d);C=np.broadcast_to(np.asarray(col,np.float32),D.shape).copy()
        E=None
        if colf is not None: C=colf(D.mean(1),C)
        T,Nn=f(p),f(n)
        if cut is not None:
            k=cut(D.mean(1));T,Nn,C=T[k],Nn[k],C[k]
        s.tris(T,Nn,C,em)
    def light(s,p,c,r): s.lights.append([*p,*c,r])
    def cat(s): return [np.ascontiguousarray(np.concatenate(x).reshape(-1,3),np.float32) for x in(s.p,s.n,s.c,s.e)]
    def bake(s,sun_d,sun_c,amb,ao=40,aod=3.):
        p,n,c,e=s.cat();o=np.zeros_like(p);sd=np.array(sun_d,float);sd/=np.linalg.norm(sd)
        li=np.array(s.lights,np.float32).reshape(-1,7)
        L.bake(len(p)//3,F(p),F(n),F(c),F(e),F(o),F(np.r_[sd,sun_c]),F(np.array(amb,float)),len(li),F(li) if len(li) else None,ao,cf(aod))
        return p,o
def render(p,o,cam,f,cx,cy,w,h,ss,sky,fogc=(0,0,0),f0=1e6,f1=2e6,zfar=1e9):
    W,H=w*ss,h*ss;fb=np.zeros((H,W,4),np.float32)
    if sky is not None: fb[...,:3]=np.repeat(np.repeat(sky,ss,0),ss,1)
    L.render(len(p)//3,F(p),F(o),F(np.array(cam,float)),cf(f*ss),cf(cx*ss),cf(cy*ss),W,H,fb.ctypes.data_as(ctypes.POINTER(cf)),F(np.array(fogc,float)),cf(f0),cf(f1),cf(zfar))
    return fb.reshape(h,ss,w,ss,4).mean((1,3))
