import numpy as np, ctypes, os
_l=ctypes.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)),'tracer.so'))
F=ctypes.POINTER(ctypes.c_float)
def p(a): return a.ctypes.data_as(F)
class Mesh:
    def __init__(s): s.t=[]
    def tri(s,a,b,c,col,emis=0,spec=.2,n=None):
        a,b,c=map(lambda v:np.array(v,float),(a,b,c))
        if n is None:
            m=np.cross(b-a,c-a); m/=np.linalg.norm(m)+1e-12; n=(m,m,m)
        s.t.append(np.concatenate([a,b,c,*n,col,[emis,spec]]))
    def quad(s,a,b,c,d,col,**k): s.tri(a,b,c,col,**k); s.tri(a,c,d,col,**k)
    def box(s,lo,hi,col,bevel=0,**k):
        x0,y0,z0=lo;x1,y1,z1=hi
        P=lambda i,j,l:((x0,x1)[i],(y0,y1)[j],(z0,z1)[l])
        for q in [((0,0,0),(1,0,0),(1,1,0),(0,1,0)),((0,0,1),(0,1,1),(1,1,1),(1,0,1)),((0,0,0),(0,1,0),(0,1,1),(0,0,1)),
                  ((1,0,0),(1,0,1),(1,1,1),(1,1,0)),((0,1,0),(1,1,0),(1,1,1),(0,1,1)),((0,0,0),(0,0,1),(1,0,1),(1,0,0))]:
            s.quad(*[P(*v) for v in q],col,**k)
    def lathe(s,prof,col,seg=16,axis=2,at=(0,0,0),scale=(1,1,1),smooth=True,**k):
        """prof: [(pos along axis, radius)]"""
        prof=np.array(prof,float); an=np.linspace(0,2*np.pi,seg+1)
        def pt(z,r,a):
            v=[r*np.cos(a),r*np.sin(a),z]
            if axis==0: v=[v[2],v[0],v[1]]
            if axis==1: v=[v[0],v[2],v[1]]
            return np.array(v)*scale+at
        for i in range(len(prof)-1):
            (z0,r0),(z1,r1)=prof[i],prof[i+1]
            sl=np.array([-(r1-r0),z1-z0]); sl/=np.linalg.norm(sl)+1e-9
            def nr(a):
                v=[sl[1]*np.cos(a),sl[1]*np.sin(a),sl[0]]
                if axis==0: v=[v[2],v[0],v[1]]
                if axis==1: v=[v[0],v[2],v[1]]
                v=np.array(v)/scale; return v/(np.linalg.norm(v)+1e-9)
            for j in range(seg):
                a,b=an[j],an[j+1]; A,B,C,D=pt(z0,r0,a),pt(z0,r0,b),pt(z1,r1,b),pt(z1,r1,a)
                na,nb=(nr(a),nr(b)) if smooth else (None,None)
                if r0>1e-6: s.tri(A,B,C,col,n=(na,nb,nb) if smooth else None,**k)
                if r1>1e-6: s.tri(A,C,D,col,n=(na,nb,na) if smooth else None,**k)
    def ball(s,at,r,col,seg=16,scale=(1,1,1),**k):
        a=np.linspace(-np.pi/2,np.pi/2,seg//2+1)
        s.lathe([(np.sin(q)*r,np.cos(q)*r) for q in a],col,seg,at=at,scale=scale,**k)
    def spike(s,base,tip,r,col,seg=6,**k):
        base,tip=np.array(base,float),np.array(tip,float); d=tip-base; d/=np.linalg.norm(d)
        u=np.cross(d,[.3,1,.2]); u/=np.linalg.norm(u); v=np.cross(d,u)
        R=[base+r*(np.cos(a)*u+np.sin(a)*v) for a in np.linspace(0,2*np.pi,seg+1)]
        for i in range(seg): s.tri(R[i],R[i+1],tip,col,**k)
    def arr(s): return np.array(s.t,np.float32).reshape(-1,23)
def mirror(a):
    b=a.copy(); b[:,[0,3,6,9,12,15]]*=-1; return np.concatenate([a,b])
def shift(a,dx=0,dy=0,dz=0):
    b=a.copy(); b[:,[0,3,6]]+=dx; b[:,[1,4,7]]+=dy; b[:,[2,5,8]]+=dz; return b
def xform(a,M):
    b=a.copy(); M=np.array(M,np.float32)
    for i in range(6): b[:,i*3:i*3+3]=a[:,i*3:i*3+3]@M.T
    return b
def rot(rx=0,ry=0,rz=0):
    cx,sx,cy,sy,cz,sz=np.cos(rx),np.sin(rx),np.cos(ry),np.sin(ry),np.cos(rz),np.sin(rz)
    X=np.array([[1,0,0],[0,cx,-sx],[0,sx,cx]]);Y=np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]]);Z=np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])
    return Z@X@Y
def render(tris,W,H,cam,lights,env,ss=3):
    t=np.ascontiguousarray(tris,np.float32); c=np.array(cam,np.float32);l=np.array(lights,np.float32).reshape(-1,8);e=np.array(env,np.float32)
    o=np.zeros((H,W,4),np.float32)
    _l.render(p(t),len(t),W,H,ss,p(c),p(l),len(l),p(e),p(o)); return o
