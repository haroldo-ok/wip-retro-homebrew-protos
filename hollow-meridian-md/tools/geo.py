"""Polygon modelling helpers + wrapper round the C renderer. x right, y forward, z up, metres."""
import numpy as np, ctypes, os
L=ctypes.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)),'rt.so'))
F=ctypes.POINTER(ctypes.c_float)
def fp(a): return a.ctypes.data_as(F)
class Mesh:
    def __init__(s): s.v=[];s.c=[];s.o=[]
    def tri(s,a,b,c,col,em=0): s.v.append(np.array([a,b,c],float));s.c.append((*col,em))
    def quad(s,a,b,c,d,col,em=0): s.tri(a,b,c,col,em);s.tri(a,c,d,col,em)
    def fan(s,ps,col,em=0):
        for i in range(1,len(ps)-1): s.tri(ps[0],ps[i],ps[i+1],col,em)
    def loft(s,rings,col,em=0,cap=True):
        "rings: list of equal-length point lists"
        for A,B in zip(rings,rings[1:]):
            n=len(A)
            for i in range(n): s.quad(A[i],A[(i+1)%n],B[(i+1)%n],B[i],col,em)
        if cap: s.fan(rings[0],col,em);s.fan(rings[-1],col,em)
    def prism(s,x,y,z0,z1,r0,r1,n,col,em=0,rot=0,sx=1,sy=1,dx=0,dy=0):
        a=np.arange(n)*2*np.pi/n+rot
        R=lambda r,z,ox,oy:[(x+ox+np.cos(t)*r*sx,y+oy+np.sin(t)*r*sy,z) for t in a]
        s.loft([R(r0,z0,0,0),R(max(r1,1e-4),z1,dx,dy)],col,em)
    def box(s,x0,x1,y0,y1,z0,z1,col,em=0,t=1.0):
        "t = top taper"
        cx,cy=(x0+x1)/2,(y0+y1)/2
        A=[(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0)]
        B=[(cx+(p[0]-cx)*t,cy+(p[1]-cy)*t,z1) for p in A]
        s.loft([A,B],col,em)
    def tube(s,p,q,r0,r1,n,col,em=0):
        p=np.array(p,float);q=np.array(q,float);d=q-p;d/=np.linalg.norm(d)
        u=np.cross(d,(0,0,1) if abs(d[2])<.9 else (1,0,0));u/=np.linalg.norm(u);w=np.cross(d,u)
        R=lambda c,r:[c+r*(np.cos(t)*u+np.sin(t)*w) for t in np.arange(n)*2*np.pi/n+np.pi/n]
        s.loft([R(p,r0),R(q,max(r1,1e-4))],col,em)
    def torus(s,c,R,r,ax,n,m,col,em=0,a0=0,a1=2*np.pi):
        ax=np.array(ax,float);ax/=np.linalg.norm(ax);u=np.cross(ax,(0,0,1) if abs(ax[2])<.9 else (1,0,0));u/=np.linalg.norm(u);w=np.cross(ax,u);c=np.array(c,float)
        full=abs(a1-a0-2*np.pi)<1e-6;rs=[]
        for i in range(n+1):
            t=a0+(a1-a0)*i/n;e=np.cos(t)*u+np.sin(t)*w
            rs.append([c+e*R+r*(np.cos(p)*e+np.sin(p)*ax) for p in np.arange(m)*2*np.pi/m])
        s.loft(rs,col,em,cap=not full)
    def ball(s,c,r,n,m,col,em=0,squash=1,colf=None):
        rs=[[(c[0]+r*np.sin(np.pi*j/m)*np.cos(2*np.pi*i/n),c[1]+r*np.sin(np.pi*j/m)*np.sin(2*np.pi*i/n),c[2]+r*squash*np.cos(np.pi*j/m)) for i in range(n)] for j in range(m+1)]
        for j in range(m):
            for i in range(n):
                k=colf(i,j) if colf else col
                s.quad(rs[j][i],rs[j][(i+1)%n],rs[j+1][(i+1)%n],rs[j+1][i],k,em)
    def group(s):
        "close current triangles as one culling group"
        st=s.o[-1][1] if s.o else 0
        if len(s.v)>st:s.o.append((st,len(s.v)))
    def add(s,m,pos=(0,0,0),yaw=0,scale=1):
        "yaw clockwise seen from above"
        s.group();c,si=np.cos(yaw),np.sin(yaw);R=np.array([[c,si,0],[-si,c,0],[0,0,1]])
        for t,k in zip(m.v,m.c): s.v.append((t*scale)@R.T+np.array(pos,float));s.c.append(k)
        s.group()
def norm(v): v=np.array(v,np.float32);return v/np.linalg.norm(v)
def render(m,rays,org,ss,sun=(-.5,-.55,.75),suncol=(1,1,1),amb=(.35,.35,.4),fog=(0,0,0),fogd=0,shadow=1):
    m.group();v=np.array(m.v,np.float32).reshape(-1,9);c=np.array(m.c,np.float32)
    ob=[]
    for a,b in m.o:
        p=v[a:b].reshape(-1,3);q=(p.min(0)+p.max(0))/2;ob.append((*q,np.sqrt(((p-q)**2).sum(1).max())*1.001+1e-3,a,b))
    ob=np.array(ob,np.float32);rays=np.ascontiguousarray(rays,np.float32);n=rays.shape[0]*rays.shape[1]
    out=np.zeros((*rays.shape[:2],4),np.float32);A=lambda x:fp(np.array(x,np.float32))
    v=np.ascontiguousarray(v);c=np.ascontiguousarray(c)
    L.render(fp(v),fp(c),len(v),fp(ob),len(ob),A(org),fp(rays),n,ss,fp(norm(sun)),A(suncol),A(amb),A(fog),ctypes.c_float(fogd),shadow,fp(out))
    return out
FOC=1024/(2*np.pi); HOR=96
def cyl(x0,y0,w,h,ss=4,foc=FOC):
    "cylindrical rays: x0 = bearing px (0=+y), y0 = screen row relative to horizon"
    o=(np.arange(ss)+.5)/ss
    X=(x0+np.arange(w)[:,None]+o).reshape(w,ss);Y=(y0+np.arange(h)[:,None]+o).reshape(h,ss)
    th=(X/foc)[None,:,None,:];z=(-Y/foc)[:,None,:,None]
    th=np.broadcast_to(th,(h,w,ss,ss));z=np.broadcast_to(z,(h,w,ss,ss))
    return np.stack([np.sin(th),np.cos(th),z],-1).reshape(h,w,ss*ss,3)
def persp(w,h,foc,cx,cy,pitch=0,ss=4):
    o=(np.arange(ss)+.5)/ss
    X=np.broadcast_to(((np.arange(w)[:,None]+o)-cx)[None,:,None,:]/foc,(h,w,ss,ss));Z=np.broadcast_to((cy-(np.arange(h)[:,None]+o))[:,None,:,None]/foc,(h,w,ss,ss))
    c,s=np.cos(pitch),np.sin(pitch)
    return np.stack([X,c-s*Z,s+c*Z],-1).reshape(h,w,ss*ss,3)
