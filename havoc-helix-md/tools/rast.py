import ctypes,numpy as np,os,subprocess
D=os.path.dirname(os.path.abspath(__file__))
def lib(n,*fl):
    so=f'{D}/../gen/lib{n}.so';s=f'{D}/{n}.c'
    if not os.path.exists(so) or os.path.getmtime(so)<os.path.getmtime(s):subprocess.check_call(['gcc','-O3','-march=native','-ffast-math','-shared','-fPIC','-o',so,s,'-lm',*fl])
    return ctypes.CDLL(so)
L=lib('rast')
def P(a):return a.ctypes.data_as(ctypes.c_void_p) if a is not None else None
F=ctypes.c_float
def render(T,C,cam,f,cx,cy,W,H,ss,sth=(),scol=(),fog=None):
    T=np.ascontiguousarray(T,np.float32);C=np.ascontiguousarray(C,np.uint16)
    cam=np.ascontiguousarray(cam,np.float32);s=np.array(sth or [0],np.float32);sc=np.array(scol or [0],np.uint16)
    o=np.zeros((H,W),np.uint16);z=np.zeros((H,W),np.float32);fg=np.array(fog,np.float32) if fog else None
    L.render(P(T),P(C),len(T),P(cam),F(f),F(cx),F(cy),W,H,ss,P(s),P(sc),len(scol),P(fg),P(o),P(z))
    return o,z
def render_rgb(T,RGB,cam,f,cx,cy,W,H,ss):
    T=np.ascontiguousarray(T,np.float32);C=np.ascontiguousarray(RGB,np.uint8);cam=np.ascontiguousarray(cam,np.float32);o=np.zeros((H,W,4),np.float32)
    L.render_rgb(P(T),P(C),len(T),P(cam),F(f),F(cx),F(cy),W,H,ss,P(o));return o
def look(pos,at,up=(0,1,0)):
    pos=np.array(pos,float);f=np.array(at,float)-pos;f/=np.linalg.norm(f)
    r=np.cross(up,f);r/=np.linalg.norm(r);return np.concatenate([pos,r,np.cross(f,r),f])
class Mesh:
    def __init__(s):s.t=[];s.c=[]
    def quad(s,a,b,c,d,col):
        s.t+=[(*a,*b,*c),(*a,*c,*d)];s.c+=[col|4096,col|4096]
    def tri(s,a,b,c,col):s.t.append((*a,*b,*c));s.c.append(col)
    def box(s,c,sz,cols,ax=None):
        """cols: (top, x-sides, z-sides[, bottom]); ax: 3x3 rows right,up,fwd"""
        A=np.eye(3) if ax is None else np.array(ax);c=np.array(c,float);h=np.array(sz)/2.
        p=lambda x,y,z:c+A[0]*x*h[0]+A[1]*y*h[1]+A[2]*z*h[2]
        t,sx,sz_=cols[:3];b=cols[3] if len(cols)>3 else sz_
        s.quad(p(-1,1,-1),p(1,1,-1),p(1,1,1),p(-1,1,1),t);s.quad(p(-1,-1,-1),p(1,-1,-1),p(1,-1,1),p(-1,-1,1),b)
        for k in(-1,1):
            s.quad(p(k,-1,-1),p(k,1,-1),p(k,1,1),p(k,-1,1),sx if np.isscalar(sx) else sx[(k+1)//2]);s.quad(p(-1,-1,k),p(1,-1,k),p(1,1,k),p(-1,1,k),sz_)
    def arr(s,sun=(.45,.75,-.48),two=True):
        """bake a 4-step light level from the face normal. materials with bit 10 set are self-lit; bit 9 = never hazed"""
        T=np.array(s.t,np.float32).reshape(-1,9);c=np.array(s.c,np.int64);P=T.reshape(-1,3,3)
        n=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]);q=np.nonzero(c&4096)[0];n[q[0::2]]+=n[q[1::2]];n[q[1::2]]=n[q[0::2]];n/=np.maximum(np.linalg.norm(n,axis=1),1e-9)[:,None];su=np.array(sun)/np.linalg.norm(sun)
        d=n@su;d=np.where(n[:,1]<-.35,d,np.abs(d)) if two else d
        # winding is not consistent, so orient: mostly horizontal faces are treated as facing up
        up=np.abs(n[:,1])>.6;d=np.where(up,.95,d)
        sh=np.where(d>.8,2,np.where(d>.42,1,0));sh=np.where(c&1024,2,sh);sh=np.where(c&2048,(c>>5)&3,sh)
        return T,((c&31)|sh<<5|(c&512)).astype(np.uint16)
