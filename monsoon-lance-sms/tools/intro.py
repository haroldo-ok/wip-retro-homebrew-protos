"""Pre-rendered opening: four shots, letterboxed, captions baked into the lower bar."""
import sys,os;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from world import *
from models import craft,glyph
H0=24;HH=136
MAP=np.array([0,0,8,10,9,13,12,15,9,8,8,7,7,7,7,14],np.uint8)   # craft (sprite colours) -> scenery colours
class Scene(World):
    def __init__(s):s.q=[];s.c=[];s.g=[];s.anch=[];s.grp=-1e9;s.lv=0
    def done(s):
        s.Q=np.array(s.q,np.float32);s.C=np.array(s.c,np.uint8);s.G=np.array(s.g);s.lo=s.Q[:,:,1].min(1);s.hi=s.Q[:,:,1].max(1);return s
def craft_quads(ph,pos,sc,yaw=0,roll=0,pitch=0,look=(0,1,-.3)):
    m=craft(ph);q=np.array(m.q,float)
    def rot(q,a,i,j):
        c,d=math.cos(a),math.sin(a);o=q.copy();o[...,i]=c*q[...,i]-d*q[...,j];o[...,j]=d*q[...,i]+c*q[...,j];return o
    q=rot(rot(rot(q,-roll,0,2),pitch,1,2),yaw,0,1)
    n=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]);k=np.linalg.norm(n,axis=1)<1e-6;n[k]=np.cross(q[k,2]-q[k,0],q[k,3]-q[k,0]);n/=np.linalg.norm(n,axis=1)[:,None]+1e-9
    n*=np.where(n@np.array(look,float)>0,-1,1)[:,None]
    l=np.array([-.45,-.35,.82]);l/=np.linalg.norm(l);sh=np.clip(((n@l+.25)*3.2).astype(int),0,3)
    return (q*sc+np.array(pos)).astype(np.float32),MAP[[mm[i] for mm,i in zip(m.m,sh)]]
def frame(sc,cam,cap,extra=None,hz=0,lo=-3000,hi=6000):
    cam=list(cam)+[0]*(15-len(cam))
    o,_=sc.view(cam,lo,hi,hz,H=HH,extra=extra)
    f=np.zeros((192,256),np.uint8);f[H0:H0+HH]=o
    for r,t in enumerate(cap):
        x=(32-len(t))//2*8;y=168+r*8
        for ch in t:
            if ch!=' ':
                g=glyph(ch);f[y:y+7,x+1:x+6][g>0]=9
            x+=8
    return f
def city(remap=None):
    w=World(0);k=w.G<-1e8                 # no bridges or pylons in the way of the camera
    w.Q=w.Q[k];w.C=w.C[k];w.G=w.G[k];w.lo=w.lo[k];w.hi=w.hi[k]
    if remap:w.C=np.array(remap,np.uint8)[w.C]
    return w
def carrier_front(s,x,y,z):
    b=lambda x0,x1,y0,y1,z0,z1,m,**k:s.box(x+x0,x+x1,y-y1,y-y0,z+z0,z+z1,m,**k)
    b(-22,22,-34,44,-10,14,A,under=True);b(-14,14,44,66,-6,8,B,under=True)
    for d in(-1,1):
        b(*sorted((d*22,d*64)),-14,24,-5,7,B,under=True);s.prism(x+d*76,y-4,26,z-12,z+12,A,8)
        b(*sorted((d*12,d*18)),-34,-14,14,34,B)
        s.quad((x+d*70,y-31,z-4),(x+d*82,y-31,z-4),(x+d*82,y-31,z+4),(x+d*70,y-31,z+4),15)
    s.quad((x-9,y-67,z-2),(x+9,y-67,z-2),(x+9,y-67,z+5),(x-9,y-67,z+5),14)
def shots():
    """yields (palette index, [frames], rain?)"""
    e=lambda t:t*t*(3-2*t)
    w=city();y0=w.c0+330;R=math.radians
    # 1: over the drowned rooftops
    n=56;a=[]
    for i in range(n):
        t=i/(n-1);cap=["2091. THE RAIN DOES NOT STOP."] if i<30 else ["THE CITIES ARE GOING UNDER."]
        a.append(frame(w,[w.cx(y0+i*4)*.6,y0+i*4,230-90*e(t),R(20-12*e(t)),R(-10+16*t),230,200,128,62,60],cap))
    yield 4,a,1
    # 2: the storm carrier comes out of the murk
    sk=Scene();rr=random.Random(9);n=52;a=[]
    for y in range(-200,2600,200):sk.flat(-1600,1600,y,y+200,0,5)
    for y in range(1500,240,-120):
        for x in range(-560,561,112):
            if abs(x)<90 and y<700 or rr.random()<.25:continue
            hh=rr.choice((40,60,85,120) if abs(x)<200 else (70,110,150));sk.box(x-38,x+38,y,y+70,0,hh,A if rr.random()<.6 else B,34)
    sk.done()
    for i in range(n):
        t=i/(n-1);d=1000-690*e(t);c=Scene()
        carrier_front(c,46*math.cos(t*2.4),d,215+20*math.sin(t*3))
        cap=["SOMEONE BUILT THE STORM."] if i<26 else ["SOMEONE CAN BREAK IT."]
        a.append(frame(sk,[0,200+t*30,165,R(-3),0,200,200,128,78,50],cap,(np.array(c.q,np.float32),np.array(c.c,np.uint8))))
    yield 4,a,1
    # 3: hangar, rotors winding up
    h=Scene();W=230;Z=150
    h.flat(-W,W,-W,W,0,5)
    for k in range(-3,4):h.flat(k*64-2,k*64+2,-W,W,.6,6)
    for p,q in(((-W,W),(W,W)),((W,W),(W,-W)),((-W,-W),(-W,W)),((W,-W),(-W,-W))):
        P=lambda t,z,k=1:((p[0]+(q[0]-p[0])*t)*k,(p[1]+(q[1]-p[1])*t)*k,z)
        h.quad(P(0,0),P(1,0),P(1,Z),P(0,Z),4)
        for t in(.08,.3,.52,.74):h.quad(P(t,20,.99),P(t+.14,20,.99),P(t+.14,96,.99),P(t,96,.99),3);h.quad(P(t,110,.99),P(t+.14,110,.99),P(t+.14,118,.99),P(t,118,.99),6)
    for r,z,c in((66,1,8),(60,2,7),(54,3,8)):
        v=[(math.cos(k*math.tau/12)*r,math.sin(k*math.tau/12)*r,z) for k in range(12)]
        for k in range(1,11,2):h.quad(v[0],v[k],v[k+1],v[min(k+2,11)],c)
    h.done();n=56;a=[];ph=0.
    for i in range(n):
        t=i/(n-1);ph+=max(0,(i-14))*.035 if i<40 else .95
        yaw=R(-48+80*e(t));pit=R(24-10*t);D=190-60*e(t)
        look=(math.sin(yaw)*math.cos(pit),math.cos(yaw)*math.cos(pit),-math.sin(pit))
        cap=["ONE PILOT STILL FLIES."] if i<28 else ["ONE CRAFT IS LEFT."]
        a.append(frame(h,[0,0,24,pit,yaw,D,250,128,72,30],cap,craft_quads(ph,(0,0,20),3.6,look=look)))
    yield 5,a,0
    # 4: launch into the dawn
    rm=list(range(16));rm[12]=10;rm[13]=11;rm[7]=8;rm[15]=14
    w=city(rm);n=52;a=[];ph=0;yb=w.c0+420
    for i in range(n):
        t=i/(n-1);ph+=.95;cy=yb+i*9
        up=e(min(1,t*2.2));go=max(0,(t-.62)/.38);d=125+620*go*go
        x=w.cx(cy)
        roll=.55*math.sin(t*7)*(1-go)
        q=craft_quads(ph,(x+24*math.sin(t*7-.6)*(1-go)+(w.cx(cy+d)-x)*go,cy+d,60+up*58+30*go),1.9,roll=roll,pitch=.25*(1-up)+.12*go)
        cap=["KESTREL-9. CLEAR TO FLY."] if i<32 else [""]
        a.append(frame(w,[x,cy+200,112,R(7),math.atan2(w.cx(cy+150)-x,150)*.5,200,200,128,82,90],cap,q))
    yield 6,a,0
if __name__=='__main__':
    from PIL import Image
    im=[]
    for p,a,_ in shots():im.append(np.concatenate([show(a[k],p) for k in(2,len(a)//3,2*len(a)//3,len(a)-6)],1))
    Image.fromarray(np.concatenate(im,0)).save('prev/intro.png')
