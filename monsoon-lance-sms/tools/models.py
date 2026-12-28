import numpy as np,math
from world import rast
SP=[(0,0,0),(0,0,0),(1,1,1),(2,2,2),(3,3,3),(0,1,0),(1,2,0),(2,3,0),(3,3,1),(1,0,0),(2,0,0),(3,0,0),(3,2,1),(3,3,0),(3,2,0),(0,3,3)]
LIME=[5,6,7,8];RED=[9,10,11,12];GREY=[2,3,3,4];DARK=[1,2,2,3];GLS=[15,15,15,4];ORG=[10,14,14,13];WHT=[3,3,4,4];BL=[2,2,3,3]
class M:
    def __init__(s):s.q=[];s.m=[]
    def quad(s,*p,m):s.q.append(p);s.m.append(m)
    def box(s,x0,x1,y0,y1,z0,z1,m):
        P=lambda i,j,k:((x0,x1)[i],(y0,y1)[j],(z0,z1)[k])
        for f in((0,0,1),(1,0,1),(1,1,1),(0,1,1)),((0,0,0),(1,0,0),(1,1,0),(0,1,0)),((0,0,0),(1,0,0),(1,0,1),(0,0,1)),((0,1,0),(1,1,0),(1,1,1),(0,1,1)),((0,0,0),(0,1,0),(0,1,1),(0,0,1)),((1,0,0),(1,1,0),(1,1,1),(1,0,1)):
            s.quad(*[P(*v) for v in f],m=m)
    def lathe(s,prof,c,ax,m,n=12,sz=1.,mf=None):
        """prof: (t,r) along axis ax ('y' or 'z')"""
        for (t0,r0),(t1,r1) in zip(prof,prof[1:]):
            for i in range(n):
                p=[]
                for t,r,j in((t0,r0,i),(t0,r0,i+1),(t1,r1,i+1),(t1,r1,i)):
                    a=math.tau*j/n;u,v=math.cos(a)*r,math.sin(a)*r*sz
                    p.append((c[0]+u,c[1]+t,c[2]+v) if ax=='y' else (c[0]+u,c[1]+v,c[2]+t))
                am=math.tau*(i+.5)/n
                s.quad(*p,m=mf(t0,am) if mf else m)
    def rotor(s,c,r,a,m=WHT,w=1.3,n=2):
        for k in range(n):
            b=a+k*math.pi/n;dx,dy=math.cos(b),math.sin(b)
            s.quad(*[(c[0]+dx*r*u-dy*w*v,c[1]+dy*r*u+dx*w*v,c[2]) for u,v in((-1,-1),(1,-1),(1,1),(-1,1))],m=m)
    def ring(s,c,r0,r1,z,m,n=12):
        for i in range(n):
            a,b=math.tau*i/n,math.tau*(i+1)/n
            s.quad(*[(c[0]+math.cos(t)*r,c[1]+math.sin(t)*r,z) for t,r in((a,r0),(b,r0),(b,r1),(a,r1))],m=m)
    def draw(s,w,h,scale,pitch,roll=0,yaw=0,cy=0,S=4,outline=True,pal=None):
        q=np.array(s.q,float)
        def rot(q,a,i,j):
            c,d=math.cos(a),math.sin(a);o=q.copy();o[...,i]=c*q[...,i]-d*q[...,j];o[...,j]=d*q[...,i]+c*q[...,j];return o
        q=rot(q,-roll,0,2);q=rot(q,yaw,0,1)
        n=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]);k=np.linalg.norm(n,axis=1)<1e-6
        n[k]=np.cross(q[k,2]-q[k,0],q[k,3]-q[k,0]);n/=np.linalg.norm(n,axis=1)[:,None]+1e-9
        p=pitch;F=np.array([0,math.cos(p),-math.sin(p)]);n*=np.where(n@F>0,-1,1)[:,None]
        l=np.array([-.45,-.35+.0,.82]);l/=np.linalg.norm(l);U=np.array([0,math.sin(p),math.cos(p)]);l=l+U*.35;l/=np.linalg.norm(l)
        d=n@l;sh=np.clip(((d+.25)*3.2).astype(int),0,3)
        col=np.array([mm[i] for mm,i in zip(s.m,sh)],np.uint8)
        o,z=rast(q,col,[0,0,0,pitch,0,0,scale*S,w*S/2,(h/2+cy)*S,0,0,0,0,0,1],w*S,h*S,0)
        t=o.reshape(h,S,w,S).transpose(0,2,1,3).reshape(h,w,S*S);out=np.zeros((h,w),np.uint8)
        for y in range(h):
            for x in range(w):
                b=np.bincount(t[y,x],minlength=16)
                if b[0]<=S*S*.6:b[0]=0;out[y,x]=b.argmax()
        if outline:
            a=out>0;e=np.zeros_like(a);e[1:]|=a[:-1];e[:-1]|=a[1:];e[:,1:]|=a[:,:-1];e[:,:-1]|=a[:,1:];out[e&~a]=1
        return out
R90=math.pi/2
def craft(ph):
    """KESTREL-9: side-by-side twin rotor gunship"""
    m=M()
    m.lathe([(-9,.6),(-7,2),(-2,3.1),(3,3.2),(7,2.4),(10,.5)],(0,0,0),'y',LIME,12,1.1,lambda t,a:GLS if t>=3 and math.sin(a)>.2 else (GREY if math.sin(a)<-.5 else LIME))
    m.box(-8.5,8.5,-1.6,1.4,.6,1.8,LIME)
    for sd in(-1,1):
        m.lathe([(-4,.4),(-3,1.5),(2.5,1.5),(4,.4)],(sd*8.4,0,.8),'y',ORG,8)
        m.box(sd*8.4-.6,sd*8.4+.6,-.6,.6,1.5,4,DARK);m.rotor((sd*8.4,0,4.2),7.4,ph*sd,n=1,w=1.5)
        m.box(sd*2.6-.4,sd*2.6+.4,-11,-6.5,0,4.2,ORG)
        m.box(sd*4.6-.7,sd*4.6+.7,-1,5,-1.6,-.4,DARK)
    m.box(-3,3,-10.5,-8,.2,1,LIME)
    return m
def drone(ph):
    m=M();m.lathe([(-2.5,.5),(-1.5,3),(.5,3.4),(2.5,.6)],(0,0,0),'z',RED,10)
    m.lathe([(0,1.4),(1,.3)],(0,-3,0),'z',ORG,6)
    for k in range(3):
        a=math.tau*k/3+R90;c=(math.cos(a)*5,math.sin(a)*5,0)
        m.lathe([(-.8,2.7),(.8,2.7)],c,'z',GREY,10);m.rotor((c[0],c[1],1),2.4,ph+k,BL,.6)
    return m
def dart():
    m=M();m.lathe([(-9,.2),(-3,1.6),(4,2),(7,1.2)],(0,0,0),'y',DARK,8)
    for sd in(-1,1):
        m.quad((sd*1,-4,0),(sd*8,4,-1),(sd*8,7,-1),(sd*1,5,0),m=RED);m.quad((sd*8,3,-1.2),(sd*8,8,-1.2),(sd*8.6,8,3),(sd*8.6,5,3),m=ORG)
    m.lathe([(0,1.2),(.6,.2)],(0,-3,1.4),'z',GLS,6);return m
def skiff():
    m=M();m.box(-5,5,-10,11,-2,0,DARK);m.box(-4,4,-12,9,0,2,GREY);m.box(-2.5,2.5,2,8,2,5,RED)
    m.lathe([(0,2.4),(2.4,1.8)],(0,-4,2),'z',RED,8);m.box(-.6,.6,-11,-5,3.4,4.4,DARK)
    for sd in(-1,1):m.lathe([(0,2),(1,2)],(sd*4,9,2),'z',GREY,8)
    return m
def turret(o):
    m=M();m.lathe([(0,7.2),(2,6.4)],(0,0,0),'z',GREY,8);m.ring((0,0),0,6.4,2,DARK,8)
    m.lathe([(0,4.6),(3,3.6)],(0,0,2),'z',RED if not o else ORG,8);m.ring((0,0),0,3.6,5,RED if not o else ORG,8)
    for sd in(-1.4,1.4):m.box(sd-.7,sd+.7,-8,-2,3,4.6,DARK)
    return m
def core(o):
    m=M();m.lathe([(0,7.4),(3,6.2)],(0,0,0),'z',GREY,12);m.ring((0,0),4,6.2,3,GREY,12)
    m.lathe([(2,4),(4,3.2),(5.4,.3)],(0,0,0),'z',(ORG if o==2 else RED) if o else DARK,10);return m
def wreck():
    m=M();m.lathe([(0,7),(1.5,5)],(0,0,0),'z',DARK,7);m.ring((0,0),0,5,.4,[1]*4,7)
    m.box(-3,2,-1,1,1,3,DARK);m.box(0,4,-4,-2,1,2,RED);return m
def pod(p=0):
    LIME=ORG if p else globals()['LIME']
    m=M();m.lathe([(-3,2),(-2,5),(2,5),(3,2)],(0,0,0),'z',WHT,10);m.ring((0,0),0,2,3,WHT);m.box(-3.4,3.4,-1.1,1.1,3,3.6,LIME);m.box(-1.1,1.1,-3.4,3.4,3,3.6,LIME);return m
def bomber():
    m=M();m.lathe([(-12,.6),(-8,2.6),(6,3),(11,1.2)],(0,0,0),'y',DARK,10)
    for sd in(-1,1):
        m.quad((sd*2,-3,0),(sd*14.5,5,0),(sd*14.5,9,0),(sd*2,7,0),m=GREY)
        m.lathe([(-7,.8),(-5,2.3),(3,2.3),(5,1)],(sd*8,2,.6),'y',RED,8)
        m.box(sd*3-.7,sd*3+.7,8,13,0,3,ORG)
    m.lathe([(0,1.8),(1.6,.3)],(0,-6,2),'z',GLS,8);m.box(-1,1,0,6,2,4,RED);return m
def tank():
    m=M();m.box(-6,6,-6,6,0,3.4,DARK);m.box(-4.6,4.6,-5,5,3.4,5,GREY);m.lathe([(0,3.6),(3,2.8)],(0,0,5),'z',RED,8);m.ring((0,0),0,2.8,8,RED,8)
    m.box(-.8,.8,-9,-2,6,7.6,GREY);return m
def wallgun():
    m=M();m.lathe([(-3,4.4),(0,5.4),(3,4.4)],(0,0,5),'y',GREY,10);m.lathe([(-4,2.6),(-3,3.4)],(0,0,5),'y',RED,8)
    m.quad((-2.6,-4,2.4),(2.6,-4,2.4),(2.6,-4,7.6),(-2.6,-4,7.6),m=ORG)
    for sd in(-1,1):m.box(sd*4.6-.9,sd*4.6+.9,-8,1,4.2,6,DARK)
    return m
def boom(k,size):
    r=np.random.RandomState(5+k);m=M();S=[.45,.85,1.,.95][k]*size
    cols=[[4]*4,[13,13,4,4],[10,14,14,13],[2,2,10,14]][k]
    for _ in range(9):
        a,b=r.rand()*math.tau,r.rand()**.5*S*.55;q=S*(.28+.25*r.rand())*(1 if k<3 else .7)
        m.lathe([(-q,.1),(-q*.6,q*.8),(0,q),(q*.6,q*.8),(q,.1)],(math.cos(a)*b,math.sin(a)*b,r.rand()*3),'z',cols,8)
    return m
def tall(img):
    """8x16-sprite tile order"""
    h,w=img.shape;out=[]
    for y in range(0,h,16):
        for x in range(0,w,8):out+=[img[y:y+8,x:x+8],img[y+8:y+16,x:x+8]]
    return out
def planar(t):
    o=bytearray()
    for r in np.asarray(t).reshape(8,8):
        for p in range(4):o.append(int(sum(((int(v)>>p)&1)<<(7-i) for i,v in enumerate(r))))
    return bytes(o)
G={'A':'0E11111F111111','B':'1E11111E11111E','C':'0E11101010110E','D':'1E11111111111E','E':'1F10101E10101F','F':'1F10101E101010','G':'0E11101711110F','H':'1111111F111111','I':'0E04040404040E','J':'0702020202120C','K':'11121418141211','L':'1010101010101F','M':'111B1515111111','N':'11191513111111','O':'0E11111111110E','P':'1E11111E101010','Q':'0E11111115120D','R':'1E11111E141211','S':'0F10100E01011E','T':'1F040404040404','U':'1111111111110E','V':'11111111110A04','W':'1111111515150A','X':'11110A040A1111','Y':'11110A04040404','Z':'1F01020408101F','0':'0E11131519110E','1':'040C040404040E','2':'0E11010204081F','3':'1F02040201110E','4':'02060A121F0202','5':'1F101E0101110E','6':'0608101E11110E','7':'1F010204080808','8':'0E11110E11110E','9':'0E11110F01020C','-':'0000001F000000','.':'00000000000C0C','!':'04040404040004',':':'000C0C000C0C00'}
def glyph(c):
    b=bytes.fromhex(G[c]) if c in G else bytes(7);return np.array([[(r>>(4-i))&1 for i in range(5)] for r in b])
