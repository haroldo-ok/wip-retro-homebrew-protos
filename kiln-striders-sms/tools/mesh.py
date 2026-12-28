"""Tiny polygon modeller + wrapper for the C ray tracer."""
import ctypes,numpy as np
L=ctypes.CDLL('gen/render.so');f=np.ctypeslib.ndpointer(np.float32);I=np.ctypeslib.ndpointer(np.int32)
L.trace.argtypes=[ctypes.c_int,I,f,f,ctypes.c_int,f,f,I,f]
V=lambda *a:np.array(a,float)
def norm(v):return v/(np.linalg.norm(v)+1e-9)
class Mesh:
    def __init__(s):s.parts=[];s.mats=[]
    def add(s,tris,mat):s.parts.append(np.asarray(tris,float));s.mats.append(mat);return s
    def quads(s,Q,mat):
        s.add([t for q in Q for t in((q[0],q[1],q[2]),(q[0],q[2],q[3]))],mat)
    def box(s,c,size,mat,taper=(1,1),shift=(0,0)):
        c=V(*c);w,h,d=np.array(size)/2;tx,tz=taper;sx,sz=shift
        b=[c+V(x*w,-h,z*d) for x,z in((-1,-1),(1,-1),(1,1),(-1,1))]
        t=[c+V(x*w*tx+sx,h,z*d*tz+sz) for x,z in((-1,-1),(1,-1),(1,1),(-1,1))]
        s.quads([b,t]+[[b[i],b[(i+1)%4],t[(i+1)%4],t[i]] for i in range(4)],mat);return s
    def rod(s,p,q,r1,r2,mat,n=10,cap=None):
        p,q=V(*p),V(*q);a=norm(q-p);u=norm(np.cross(a,V(0,1,0) if abs(a[1])<.9 else V(1,0,0)));v=np.cross(a,u)
        A=[(np.cos(t),np.sin(t)) for t in np.arange(n)*2*np.pi/n]
        P=[p+r1*(x*u+y*v) for x,y in A];Q=[q+r2*(x*u+y*v) for x,y in A]
        s.quads([[P[i],P[(i+1)%n],Q[(i+1)%n],Q[i]] for i in range(n)],mat)
        T=[(q,Q[i],Q[(i+1)%n]) for i in range(n)]+[(p,P[i],P[(i+1)%n]) for i in range(n)]
        s.add(T,cap or mat);return s
    def ball(s,c,r,mat,n=10,m=6,ys=1,lo=-1):
        c=V(*c);a0=np.arcsin(lo);R=[[c+V(r*np.cos(a)*np.cos(t),r*ys*np.sin(a),r*np.cos(a)*np.sin(t)) for t in np.arange(n)*2*np.pi/n] for a in np.linspace(a0,np.pi/2,m)]
        s.quads([[R[j][i],R[j][(i+1)%n],R[j+1][(i+1)%n],R[j+1][i]] for j in range(m-1) for i in range(n)],mat);return s
    def xform(s,M,t=(0,0,0)):
        s.parts=[p@M.T+np.array(t) for p in s.parts];return s
    def join(s,o):s.parts+=o.parts;s.mats+=o.mats;return s
    def pack(s):
        ps=[0];sp=[]
        for p in s.parts:
            v=p.reshape(-1,3);c=(v.min(0)+v.max(0))/2;sp.append([*c,np.linalg.norm(v-c,axis=1).max()+1e-3]);ps.append(ps[-1]+len(p))
        T=np.concatenate(s.parts);s.N=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]);s.N/=np.linalg.norm(s.N,axis=1,keepdims=True)+1e-9
        s.M=np.concatenate([[m]*len(p) for m,p in zip(s.mats,s.parts)])
        F=np.concatenate([T[:,0],T[:,1]-T[:,0],T[:,2]-T[:,0]],1)
        s.pk=(len(s.parts),np.array(ps,np.int32),np.array(sp,np.float32).copy(),F.astype(np.float32).copy());return s
    def trace(s,O,D):
        O=np.ascontiguousarray(O,np.float32);D=np.ascontiguousarray(D,np.float32);n=len(O)
        i=np.zeros(n,np.int32);t=np.zeros(n,np.float32);L.trace(*s.pk[:4],n,O,D,i,t);return i,t
    def shade(s,O,D,sun,shadow=True,amb=.28):
        """-> material(-1 none), lightness 0..1, depth"""
        i,t=s.trace(O,D);h=i>=0;m=np.full(len(i),-1);l=np.zeros(len(i))
        N=s.N[i[h]];Dh=D[h];N=np.where((N*Dh).sum(1,keepdims=True)>0,-N,N);S=norm(V(*sun))
        k=np.clip(N@S,0,1)
        if shadow:
            P=O[h]+Dh*t[h][:,None]+N*.02;j,_=s.trace(P,np.tile(S,(len(P),1)));k=np.where(j>=0,k*.15,k)
        m[h]=s.M[i[h]];l[h]=amb+(1-amb)*k+.12*N[:,1];return m,np.clip(l,0,1),t
def rotY(a):c,s=np.cos(a),np.sin(a);return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def rotX(a):c,s=np.cos(a),np.sin(a);return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def rotZ(a):c,s=np.cos(a),np.sin(a);return np.array([[c,-s,0],[s,c,0],[0,0,1]])
