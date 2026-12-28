"""per-position table: road projection for rivals, sky plane scroll, sky sprites, track flags, minimap. 112 bytes, big endian."""
import numpy as np,struct
from track import *
OFFS=[0,1,2,3,4,6,8,11,15,20,26,34];YAWS=[-32,-24,-16,-8,0,8,16,24,32];ROLLS=[-32,-16,0,16,32];MMW,MMH=40,48
def dirs(idx):
    """sky objects: azimuth, elevation (deg). slot 0 is the sun or moon"""
    rs=np.random.RandomState(40+idx);d=[((.9,2.4,4.0)[idx],(24,30,20)[idx])]
    for k in range(7):d.append((d[0][0]+(k+.6)*2*np.pi/7.5,rs.uniform(12,34) if k%2 else rs.uniform(26,55)))
    return [np.array([np.cos(a)*np.cos(np.radians(e)),np.sin(np.radians(e)),np.sin(a)*np.cos(np.radians(e))]) for a,e in d]
def mmap(T):
    x,z=T.P[:,0],-T.P[:,2];s=min((MMW-7)/np.ptp(x),(MMH-8)/np.ptp(z));return (x-(x.max()+x.min())/2)*s+MMW/2,(z-(z.max()+z.min())/2)*s+MMH/2
def side(T,idx,z):
    N=T.N;mx,my=mmap(T);D=dirs(idx);out=b''
    for p in range(N):
        cm=cam(T,p);rec=b'';pr=lambda q:(lambda v:(v@cm[3:6],v@cm[6:9],v@cm[9:12]))(q-cm[:3])
        for o in OFFS:
            i=(p+o)%N;a=pr(T.P[i]);b=pr(T.P[i]+T.R[i]*HW);hid=a[2]<2 or b[2]<1.
            if not hid:
                x=CX+FOC*a[0]/a[2];y=CY-FOC*a[1]/a[2];rx=(CX+FOC*b[0]/b[2]-x)/2;ry=(CY-FOC*b[1]/b[2]-y)/2
                F=np.array([T.F[i]@cm[3:6],T.F[i]@cm[6:9],T.F[i]@cm[9:12]]);U=np.array([T.U[i]@cm[3:6],T.U[i]@cm[6:9]])
                yaw=np.degrees(np.arctan2(F[0],F[2])-np.arctan2(a[0],a[2]));roll=np.degrees(np.arctan2(U[0],U[1]))
                e=pr(T.P[i]+T.U[i]*.8);ex,ey=CX+FOC*e[0]/e[2],CY-FOC*e[1]/e[2]
                hid=not(0<=x<320 and 0<=y<(200 if o==0 else 175)) or abs(roll)>85 or abs(yaw)>62
                if not hid and o>0 and 0<=ey<H and 0<=ex<W:hid=z[p][int(ey)//2,int(ex)//2]>1/e[2]*1.08
            if hid:rec+=bytes((0,0,0,0,0,255));continue
            yi=int(np.argmin([abs(yaw-v) for v in YAWS]));ri=int(np.argmin([abs(roll-v) for v in ROLLS]))
            rec+=struct.pack('>hBbbB',int(x),int(min(y,254)),int(np.clip(round(rx),-120,120)),int(np.clip(round(ry),-120,120)),ri*9+yi)
        f=T.FL[p];fl=(1 if 'o' in f else 0)|(2 if f in('K','L') else 0)|(4 if f=='J' else 0)|(8 if f=='r' else 0)|(16 if 't' in f else 0)
        R,U,F=cm[3:6],cm[6:9],cm[9:12];uy=U[1];uy=np.copysign(max(abs(uy),.02),uy or 1)
        if uy<0:fl|=32
        yc=CY+(FOC*F[1]+R[1]*(8-0))/uy;sl=R[1]*16/uy     # centre of column 10, step per 16-px column
        rec+=struct.pack('>hh',int(np.clip(round(yc),-8000,8000)),int(np.clip(round(sl*16),-16000,16000)))
        rec+=bytes((int(np.clip(round(T.CV[p]*16),-120,120))&255,fl,T.IT[p][0],T.IT[p][1]&255,int(round(mx[p])),int(round(my[p]))))
        ox=[];oy=b''
        for d in D:
            v=(d@R,d@U,d@F);x=y=0;ok=v[2]>.15
            if ok:x=CX+FOC*v[0]/v[2];y=CY-FOC*v[1]/v[2];ok=-40<x<360 and -40<y<200
            ox.append(int(round(x)) if ok else -999);oy+=bytes((int(round(y))+40 if ok else 255,))
        rec+=struct.pack('>8h',*ox)+oy
        rec+=b'\0'*(112-len(rec));assert len(rec)==112;out+=rec
    return out
