"""3D polygon circuits for HAVOC HELIX: closed skyway paths with loops, helixes, jumps, tunnels."""
import numpy as np
from rast import Mesh
DS=2.2; HW=7.0
# palette indices: 0 black(never used in view) 1 sky hi 2 sky mid 3 sky low 4 ground 5 ground patch 6 road A 7 road B
# 8 rumble A 9 rumble B 10 line 11 struct light 12 struct mid 13 struct dark 14 mountain light 15 mountain dark
# materials: 1 sky-tint ice 4 ground 5 ground patch 6/7 road 8/9 rumble 10 line 11/12/13 structure light/mid/dark 14/15 mountain
# 16 foliage 17 trunk/rust 18 lit window 19 dark glass 20 oil/black 21 neon A 22 neon B 23 water/ice sheet
LIT=1024;NOFOG=512
from themes import THEMES
# segment codes: S n | C n deg | H n dy | L n side | K n dir | J (ramp,gap,land,height) ; flags: 't' tunnel 'g' gates 'o' open edges
TRACKS=[
 [('S',18,'g'),('C',34,90,''),('S','a',''),('H',22,9,''),('L',50,1,''),('S',10,''),('C',30,60,'o'),('C',26,-60,''),('S',12,'t'),('C',36,90,'t'),
  ('S',10,''),('J',8,9,9,3.5),('S','b',''),('K',52,1,''),('C',36,90,''),('S','d','g'),('H',24,-9,''),('C',34,90,'o'),('S','c','')],
 [('S',18,'g'),('H',18,8,''),('K',50,-1,''),('S','a',''),('C',30,-90,''),('C',36,110,'o'),('S',10,'t'),('C',30,70,'t'),('S','b',''),('L',50,1,''),('S',8,''),
  ('C',34,90,''),('J',8,10,9,4),('S','e',''),('C',26,-50,'o'),('C',26,50,'o'),('S',8,''),('C',34,90,''),('S','c','t'),('H',20,-8,''),('C',36,90,''),('S','d','')],
 [('S',18,'g'),('C',30,100,''),('H',16,7,''),('L',46,1,''),('S',6,''),('L',46,1,''),('S','a','o'),('C',30,-100,'o'),('C',36,90,''),('J',8,11,9,4.5),('S',6,'g'),('C',30,90,'t'),
  ('S','b','t'),('K',46,1,''),('S',6,''),('K',46,-1,''),('S','c',''),('C',34,90,'o'),('H',20,-7,''),('S','e',''),('C',30,90,''),('S','d','')],
]
def sm(t):return t*t*(3-2*t)
def path(segs,n):
    P=[];U=[];FL=[];CV=[]; p=np.zeros(3);h=0.;up=np.array([0,1.,0])
    def put(q,u,fl,cv=0.):P.append(q.copy());U.append(u);FL.append(fl);CV.append(cv)
    for s in segs:
        k=s[0];f=lambda:np.array([np.sin(h),0,np.cos(h)]);r=lambda:np.array([np.cos(h),0,-np.sin(h)])
        m=n.get(s[1],s[1]) if isinstance(s[1],str) else s[1]
        if k=='S':
            for i in range(m):put(p,up,s[2]);p=p+f()*DS
        elif k=='C':
            for i in range(m):
                e=min(1,min(i,m-1-i)/6.);d=np.radians(s[2]);w=e/ sum(min(1,min(j,m-1-j)/6.) for j in range(m))
                b=-np.sign(d)*sm(e)*min(.5,abs(d)/m*9.); put(p,up*np.cos(b)+(-r())*np.sin(b),s[3],e*np.degrees(d)/m)
                h+=d*w;p=p+f()*DS
        elif k=='H':
            y0=p[1]
            for i in range(m):put(p,up,s[3]);p=p+f()*DS;p[1]=y0+s[2]*sm((i+1)/m)
        elif k=='L':
            a=p.copy();R=m*DS/(2*np.pi);F=f();S=r()*s[2]
            for i in range(m):
                t=2*np.pi*i/m;q=a+F*(R*np.sin(t)+0*t)+up*R*(1-np.cos(t))+S*16.5*sm(i/m);put(q,up*np.cos(t)-F*np.sin(t),'L')
            p=a+S*16.5
        elif k=='K':
            a=p.copy();F=f();S=r()*s[2];H=5.5
            for i in range(m):
                t=2*np.pi*sm(i/m)*.6+2*np.pi*(i/m)*.4;put(a+F*DS*i+up*H*(1-np.cos(t))+S*H*np.sin(t),up*np.cos(t)-S*np.sin(t),'K')
            p=a+F*DS*m
        elif k=='J':
            _,a,g,l,H=s;y0=p[1]
            for i in range(a+g+l):
                if i<a:y=H*(i/a)**2*.7;fl='r'
                elif i<a+g:x=(i-a)/g;y=H*.7+H*1.6*x*(1-x)*1.6;fl='J'
                else:y=H*.7*(1-sm((i-a-g)/l));fl='l'
                q=p.copy();q[1]=y0+y;put(q,up,fl);p=p+f()*DS
    return np.array(P),np.array(U),FL,np.array(CV),p,h
def solve(segs):
    names=[s[1] for s in segs if s[0]=='S' and isinstance(s[1],str)]
    base={k:0 for k in names};*_,e0,h=path(segs,base);D=[]
    for k in names:
        b=dict(base);b[k]=1;D.append(path(segs,b)[4]-e0)
    D=np.array(D);best=None
    lo=4;rng=np.arange(lo,130,3 if len(names)<5 else 5)
    G=np.array(np.meshgrid(*[rng]*len(names),indexing='ij')).reshape(len(names),-1).T
    E=e0[None]+G@D; err=np.hypot(E[:,0],E[:,2])+G.sum(1)*.12
    b=G[np.argmin(err)];return dict(zip(names,map(int,b))),h
class Track:
    def __init__(s,idx):
        s.theme=THEMES[idx];segs=TRACKS[idx];n,h=solve(segs)
        P,U,FL,CV,e,h=path(segs,n);N=len(P);s.N=N;s.err=e;s.heading=np.degrees(h);s.free=n
        P=P-np.outer(np.arange(N)/N,e);P[:,1]+=11
        # smooth
        def smooth(A,it):
            for _ in range(it):A=(np.roll(A,1,0)+2*A+np.roll(A,-1,0))/4
            return A
        s.P=smooth(P,3);U=smooth(U,4)
        F=np.roll(s.P,-1,0)-np.roll(s.P,1,0);F/=np.linalg.norm(F,axis=1)[:,None]
        U=U-F*(U*F).sum(1)[:,None];U/=np.linalg.norm(U,axis=1)[:,None]
        s.F=F;s.U=U;s.R=np.cross(U,F);s.FL=FL;s.CV=smooth(CV,2)
        s.build(idx)
    def at(s,i,x,y):i%=s.N;return s.P[i]+s.R[i]*x+s.U[i]*y
    def build(s,idx):
        m=Mesh();N=s.N;rs=np.random.RandomState(5+idx)
        for i in range(N):
            if s.FL[i]=='J':continue
            j=i+1;A=lambda x,y=0:s.at(i,x,y);B=lambda x,y=0:s.at(j,x,y)
            Q=lambda x0,x1,c,y0=0,y1=0:m.quad(A(x0,y0),A(x1,y1),B(x1,y1),B(x0,y0),c)
            rd=6 if (i//6)%2 else 7; ru=8 if (i//3)%2 else 9
            if i<3: # start grid chequers
                for k in range(8):Q(-HW+k*HW/4,-HW+(k+1)*HW/4,9 if (k+i)%2 else 13)
            else:
                w=1.0
                Q(-HW,-HW+w,ru);Q(HW-w,HW,ru)
                if s.FL[i]=='r':
                    Q(-HW+w,HW-w,10 if i%4<2 else 8)
                elif s.FL[i] in('K','L'):
                    Q(-HW+w,-1.2,rd);Q(1.2,HW-w,rd);Q(-1.2,1.2,10 if (i//3)%2 else rd)
                elif (i//3)%2:Q(-HW+w,-.35,rd);Q(-.35,.35,10);Q(.35,HW-w,rd)
                else:Q(-HW+w,HW-w,rd)
            m.quad(A(-HW,-.9),A(HW,-.9),B(HW,-.9),B(-HW,-.9),13 if i%4 else 12)   # underside
            for k in(-1,1):m.quad(A(k*HW,0),A(k*HW,-.9),B(k*HW,-.9),B(k*HW,0),12)
            if 'o' not in s.FL[i]:                       # barrier walls
                for k in(-1,1):
                    m.quad(A(k*HW,0),A(k*HW,1.1),B(k*HW,1.1),B(k*HW,0),((8 if (i//4)%3==0 else 11)|2048|(64 if k<0 else 32)))
            if 't' in s.FL[i]:                           # tunnel ribs/panels
                c=(11,12) if (i//4)%2 else (12,13)
                pts=[(-HW,0),(-HW,5.2),(-HW+2.6,7.6),(HW-2.6,7.6),(HW,5.2),(HW,0)]
                for q in range(5):
                    a,b=pts[q],pts[q+1];m.quad(A(*a),A(*b),B(*b),B(*a),((c[0],c[1],13,c[1],c[1])[q]|2048|(64,32,0,0,32)[q]) if q!=2 else (18|LIT if i%4==0 else 13|2048))
                for k in(-1,1):m.quad(A(k*(HW-.05),2.2),A(k*(HW-.05),2.9),B(k*(HW-.05),2.9),B(k*(HW-.05),2.2),(21 if k<0 else 22)|LIT)
            if 'g' in s.FL[i] and i%9==4 or i==1:        # gates
                ax=np.array([s.R[i],s.U[i],s.F[i]])
                for k in(-1,1):m.box(s.at(i,k*(HW+.8),3.6),(1.2,9,1.2),(11,12,11),ax)
                m.box(s.at(i,0,8.6),(HW*2+3,2.2,1.),(11,12,8 if i!=1 else 9),ax)
                if i==1:
                    for k in range(7):m.box(s.at(i,-6+k*2,8.6),(1,1.1,1.2),(13,13,13),ax)
            if s.FL[i]=='L' or s.FL[i]=='K':
                pass
            elif i%14==0 and s.U[i][1]>.8 and s.P[i][1]>2:   # pylons
                p=s.at(i,0,-.9);clear=True
                d=s.P-p;dd=np.hypot(d[:,0],d[:,2]);far=np.abs((np.arange(N)-i+N//2)%N-N//2)>12
                if not ((dd<10)&far&(s.P[:,1]<p[1])).any():m.box((p[0],p[1]/2,p[2]),(2.4,p[1],2.4),(12,(12,13),12))
            if abs(s.CV[i])>1.6 and i%7==0 and 't' not in s.FL[i]:  # chevron boards on the outside of bends
                k=-np.sign(s.CV[i]);ax=np.array([s.R[i],s.U[i],s.F[i]])
                m.box(s.at(i,k*(HW+2.2),2.6),(3.2,2.6,.4),(10,10,10),ax);m.box(s.at(i,k*(HW+2.2),2.6),(1.1,2.6,.6),(8,8,8),ax)
            if i%16==8 and s.FL[i] in('','g','o') and s.U[i][1]>.86 and abs(s.CV[i])<=1.6:
                k=1 if (i//16)%2 else -1;ax=np.array([s.R[i],s.U[i],s.F[i]])
                m.box(s.at(i,k*(HW+.7),3.4),(.35,7,.35),(13,13,13),ax);m.box(s.at(i,k*(HW-.6),6.9),(2.8,.35,.5),(18|LIT,12,18|LIT),ax)
        s.items(m)
        # ground patches + scenery
        lo=s.P.min(0)-90;hi=s.P.max(0)+90
        def dist(x,z):return np.hypot(s.P[:,0]-x,s.P[:,2]-z).min()
        for gx in np.arange(lo[0],hi[0],38):
            for gz in np.arange(lo[2],hi[2],38):
                x=gx+rs.uniform(-9,9);z=gz+rs.uniform(-9,9);w,d=rs.uniform(6,13,2)
                m.quad((x-w,0,z-d),(x+w,0,z-d*.6),(x+w*.8,0,z+d),(x-w*.7,0,z+d*.7),5)
                q=dist(x+17,z+17)
                if q>17 and rs.rand()<.55:s.prop(m,x+17,z+17,rs,idx,q)
        cen=(lo+hi)/2;rad=np.hypot(*(hi-lo)[[0,2]])*.5+130;k=26
        for a in range(k):
            t=2*np.pi*(a+rs.uniform(-.2,.2))/k;x=cen[0]+rad*np.cos(t);z=cen[2]+rad*np.sin(t);H=rs.uniform(22,75);w=rs.uniform(40,75)
            tx,tz=-np.sin(t),np.cos(t);ap=(x+tx*rs.uniform(-10,10),H,z+tz*8)
            if idx==0: # mesas
                f=.55;A=(x-tx*w,0,z-tz*w);B=(x+tx*w,0,z+tz*w);Cc=(x+tx*w*f,H,z+tz*w*f);D=(x-tx*w*f,H,z-tz*w*f);M=(x+tx*w*.25,0,z+tz*w*.25);M2=(x+tx*w*.2,H,z+tz*w*.2)
                m.quad(A,M,M2,D,14);m.quad(M,B,Cc,M2,15)
            elif idx==1:
                for q in range(3):
                    o=(q-1)*w*.55;hh=H*rs.uniform(.5,1.3);m.quad((x+tx*(o-14),0,z+tz*(o-14)),(x+tx*(o+14),0,z+tz*(o+14)),(x+tx*(o+14),hh,z+tz*(o+14)),(x+tx*(o-14),hh,z+tz*(o-14)),14 if q%2 else 15)
            else:
                m.tri((x-tx*w,0,z-tz*w),(x,0,z),ap,14);m.tri((x,0,z),(x+tx*w,0,z+tz*w),ap,15)
        for a in range(18):
            t=2*np.pi*(a+rs.uniform(-.25,.25))/18;R2=rad+150;x=cen[0]+R2*np.cos(t);z=cen[2]+R2*np.sin(t);H=rs.uniform(70,130)*(1.15 if idx==2 else .9);w=rs.uniform(70,120);tx,tz=-np.sin(t),np.cos(t)
            if idx==0:
                f=.6;m.quad((x-tx*w,0,z-tz*w),(x+tx*w*.1,0,z+tz*w*.1),(x+tx*w*.1,H,z+tz*w*.1),(x-tx*w*f,H,z-tz*w*f),14);m.quad((x+tx*w*.1,0,z+tz*w*.1),(x+tx*w,0,z+tz*w),(x+tx*w*f,H,z+tz*w*f),(x+tx*w*.1,H,z+tz*w*.1),15)
            elif idx==1:
                for q in range(4):
                    o=(q-1.5)*w*.5;hh=H*rs.uniform(.4,1.1);g=rs.uniform(12,20);m.quad((x+tx*(o-g),0,z+tz*(o-g)),(x+tx*(o+g),0,z+tz*(o+g)),(x+tx*(o+g),hh,z+tz*(o+g)),(x+tx*(o-g),hh,z+tz*(o-g)),14 if (q+a)%2 else 15)
            else:
                ap=(x+tx*rs.uniform(-20,20),H,z);m.tri((x-tx*w,0,z-tz*w),(x+tx*w*.1,0,z+tz*w*.1),ap,14);m.tri((x+tx*w*.1,0,z+tz*w*.1),(x+tx*w,0,z+tz*w),ap,15)
        s.sky(m,idx,cen,rad,rs)
        s.T,s.C=m.arr()
    def items(s,m):
        """road items, modelled as 3D decals: 1 boost pad, 2 repair strip, 3 oil. IT[p]=(type,lane) with lane 64 = road edge"""
        N=s.N;s.IT=[(0,0)]*N;w=1.75;ok=lambda i:s.FL[i%N] in('','g','t','o')
        def lay(i,n,ty,x):
            for k in range(n):s.IT[i+k]=(ty,int(round(x/HW*64)))
            for k in range(n):
                p=i+k;q=lambda j,dx,f,y=.13:s.at(j,x+dx,y)*(1-f)+s.at(j+1,x+dx,y)*f
                if ty==1:
                    m.quad(q(p,-w,0),q(p,w,0),q(p,w,1),q(p,-w,1),13);m.tri(q(p,-w*.85,.05,.2),q(p,w*.85,.05,.2),q(p,0,.95,.2),10)
                elif ty==2:
                    m.quad(q(p,-w,0),q(p,w,0),q(p,w,1),q(p,-w,1),9);m.quad(q(p,-.5,0,.2),q(p,.5,0,.2),q(p,.5,1,.2),q(p,-.5,1,.2),8)
                    if k==n//2:m.quad(q(p,-w*.8,0,.2),q(p,w*.8,0,.2),q(p,w*.8,1,.2),q(p,-w*.8,1,.2),8)
                else:
                    a,b=(w*[.6,1.05,.9,.5][k%4],w*[1.05,.9,.5,.2][k%4]);m.quad(q(p,-a,0),q(p,a,0),q(p,b,1),q(p,-b,1),0)
        # long boost strips hug the unguarded edge on the outside of open bends: fast, but one slip and you fall
        i=0
        while i<N:
            if s.FL[i]=='o':
                j=i
                while j<N and s.FL[j]=='o':j+=1
                c=np.mean(s.CV[i:j]);a=i+(j-i)//2-6
                lay(a,min(12,j-a-2),1,-4.6*(np.sign(c) or 1));i=j
            i+=1
        seq=[(1,-2.6),(3,1.2),(1,2.8),(2,3.4),(3,-1.4),(1,0.),(3,2.6),(2,-3.4)];k=0;i=26
        while i<N-12:
            n={1:4,2:5,3:4}[seq[k%8][0]]
            if all(ok(i+q) and s.IT[(i+q)%N][0]==0 for q in range(-4,n+4)) and all('o' not in s.FL[(i+q)%N] for q in range(n)):
                lay(i,n,*seq[k%8]);k+=1;i+=30
            else:i+=3
    def prop(s,m,x,z,rs,idx,q):
        """one piece of roadside scenery; each circuit draws from its own set"""
        B=lambda dx,y,dz,w,h,d,c:m.box((x+dx,y,z+dz),(w,h,d),c)
        k=rs.rand()
        if idx==0:
            if k<.26:   # stacked rock
                h=rs.uniform(5,16);w=rs.uniform(3,6);B(0,h/2,0,w,h,w,(14,(14,15),15));B(0,h,0,w*1.5,2,w*1.5,(11,(14,15),14))
            elif k<.42: # water tower
                B(-2,6,-2,.7,12,.7,(13,13,13));B(2,6,-2,.7,12,.7,(13,13,13));B(-2,6,2,.7,12,.7,(13,13,13));B(2,6,2,.7,12,.7,(13,13,13));B(0,14,0,6.4,5,6.4,(11,17,17));B(0,14.5,0,6.6,1,6.6,(11,11,11));B(0,17.3,0,4.4,1.6,4.4,(12,12,13))
            elif k<.70: # cactus
                h=rs.uniform(7,11);B(0,h/2,0,1.8,h,1.8,(16,16,16));B(-2.2,h*.45,0,2.8,1.4,1.4,(16,16,16));B(-3,h*.62,0,1.4,h*.4,1.4,(16,16,16));B(2,h*.6,0,2.6,1.4,1.4,(16,16,16));B(2.8,h*.78,0,1.4,h*.42,1.4,(16,16,16))
            elif k<.85: # rock arch
                B(-6,7,0,4,14,5,(14,(14,15),14));B(6,6,0,5,12,5,(14,(14,15),14));B(0,14,0,18,4,5,(11,(14,15),14))
            else:       # pump derrick
                for a,b in((-4,-4),(4,-4),(4,4),(-4,4)):m.tri((x+a-.7,0,z+b),(x+a+.7,0,z+b),(x,20,z),12)
                B(0,20,0,3,2,3,(8,8,8));B(5,15,0,13,1.5,1.5,(11,12,12));B(11,12,0,2.4,6,2.4,(8,(8,13),13))
        elif idx==1:
            if k<.55:   # tower block with lit floors
                h=rs.uniform(8,34);w=rs.uniform(5,9);B(0,h/2,0,w,h,w,(12,(12,13),12));q=(18,21,22)[rs.randint(3)]|LIT;B(0,h+1.2,0,w*.5,2.4,w*.5,(11,12,13));B(0,h+4,0,.5,4,.5,(13,13,13))
                for f in range(int(h//5)):
                    if rs.rand()<.8:B(0,3.4+f*5,0,w+.3,1.5,w+.3,(18|LIT,(18|LIT,19),18|LIT))
                B(w*.36,h*.5,0,w*.34,h*.86,w+.8,(q,q,q)) if rs.rand()<.45 else 0
            elif k<.72: # harbour crane
                for a in(-5,5):B(a,10,0,1.6,20,1.6,(11,(11,12),12))
                B(0,20,0,13,2,3,(11,(11,12),11));B(6,22,0,30,1.8,1.8,(10,10,10));B(17,16,0,.8,11,.8,(12,12,12));B(17,10,0,4,3,3,(8,(8,14),8))
            elif k<.88: # container stack
                for f in range(int(rs.uniform(2,5))):c=(8,9,10,12,11)[rs.randint(5)];B(rs.uniform(-1.5,1.5),2+f*3.6,0,11,3.4,4.5,(c,(c,13),c))
            else:       # neon billboard
                B(0,5,0,1.4,10,1.4,(12,12,12));B(0,13,0,15,8,1.2,(9,9,13));B(0,13,0,12,5,1.6,(8,8,8));B(0,13,0,7,2,2,(10,10,10))
        else:
            if k<.42:   # pine
                h=rs.uniform(7,17);w=h*.33
                for a,b in(((-w,-w),(w,-w)),((w,-w),(w,w)),((w,w),(-w,w)),((-w,w),(-w,-w))):(m.tri((x+a[0],1.6,z+a[1]),(x+b[0],1.6,z+b[1]),(x,h,z),16|(2048|(64 if a[1]+b[0]>0 else 0))),m.tri((x+a[0]*.42,1.6+(h-1.6)*.58,z+a[1]*.42),(x+b[0]*.42,1.6+(h-1.6)*.58,z+b[1]*.42),(x,h+.4,z),4))
            elif k<.58: # works tower
                h=rs.uniform(8,18);B(0,h/2,0,8,h,8,(4,(11,12),12));B(0,h+2,0,3,5,3,(8,(12,13),13));B(0,h*.66,0,8.3,1.4,8.3,(18|LIT,18|LIT,18|LIT));B(0,h*.36,0,8.3,1.4,8.3,(18|LIT,19,18|LIT))
            elif k<.76: # radar dome on a drum
                B(0,3,0,9,6,9,(12,(12,13),12));n=8;R=6.5
                for a in range(n):
                    t0,t1=2*np.pi*a/n,2*np.pi*(a+1)/n;f=lambda t,r,y:(x+np.cos(t)*r,y,z+np.sin(t)*r);c=(10,4,5,15,15,5,4,10)[a]
                    m.quad(f(t0,R,6),f(t1,R,6),f(t1,R*.72,11),f(t0,R*.72,11),c);m.tri(f(t0,R*.72,11),f(t1,R*.72,11),(x,13,z),c)
            else:       # ice crystals
                for q in range(5):
                    a=rs.uniform(-6,6);b=rs.uniform(-4,4);h=rs.uniform(7,19);w=rs.uniform(1.4,2.6);tx=rs.uniform(-3,3)
                    m.tri((x+a-w,0,z+b),(x+a,0,z+b-w),(x+a+tx,h,z+b),23);m.tri((x+a,0,z+b-w),(x+a+w,0,z+b),(x+a+tx,h,z+b),15);m.tri((x+a-w,0,z+b+.3),(x+a+w,0,z+b+.3),(x+a+tx,h,z+b+.3),1)
    def sky(s,m,idx,cen,rad,rs):
        """landmarks in the sky: a low sun or moon, plus balloons, an airship or a comet"""
        def disc(a,R,h,r,c,n=14):
            p=np.array([cen[0]+R*np.cos(a),h,cen[2]+R*np.sin(a)]);t=np.array([-np.sin(a),0,np.cos(a)]);u=np.array([0,1.,0]);q=[p+(t*np.cos(k*2*np.pi/n)+u*np.sin(k*2*np.pi/n))*r for k in range(n)]
            for k in range(1,n-1):m.tri(q[0],q[k],q[k+1],c)
        def ball(p,r,cols,sq=1.):
            n=8;lv=[(-1,0),(-.5,.8),(.25,1),(.8,.62),(1,0)]
            for (y0,r0),(y1,r1) in zip(lv,lv[1:]):
                for a in range(n):
                    t0,t1=2*np.pi*a/n,2*np.pi*(a+1)/n;f=lambda t,q,y:(p[0]+np.cos(t)*q*r*sq,p[1]+y*r,p[2]+np.sin(t)*q*r)
                    m.quad(f(t0,r0,y0),f(t1,r0,y0),f(t1,r1,y1),f(t0,r1,y1),cols[a%len(cols)])
        if idx==0:
            pass
            for k in range(4):
                a=1.3+k*1.6;p=(cen[0]+np.cos(a)*rad*.62,62+k*9,cen[2]+np.sin(a)*rad*.62);ball(p,13,(8,9) if k%2 else (10,8));m.box((p[0],p[1]-18,p[2]),(4,4,4),(13,12,13))
        elif idx==1:
            pass
            for k in range(2):
                a=.6+k*3;p=(cen[0]+np.cos(a)*rad*.6,70,cen[2]+np.sin(a)*rad*.6);ball(p,11,(11,12),2.6);m.box((p[0],57,p[2]),(16,4,6),(10,8,10))
        else:
            pass
            for k in range(3):
                a=.4+k*2.1;p=(cen[0]+np.cos(a)*rad*.62,66+k*8,cen[2]+np.sin(a)*rad*.62);ball(p,12,(8,9,10));m.box((p[0],p[1]-17,p[2]),(4,4,4),(13,12,13))
CAMBACK=8.0;CAMH=3.6;FOC=140.;W,H=320,176;CX,CY=160.,76.
def cam(t,p):
    """camera for position p (int): behind and above the road at p, in the road's own frame"""
    def lerp(A,x):
        i=int(np.floor(x));f=x-i;return A[i%t.N]*(1-f)+A[(i+1)%t.N]*f
    b=CAMBACK/DS
    c0=lerp(t.P,p-b);u=lerp(t.U,p-b*.4);u/=np.linalg.norm(u);base=c0+u*CAMH
    at=lerp(t.P,p+3.5)+lerp(t.U,p+3.5)*1.3
    # keep the car anchor fixed: aim blends chord and tangent
    f=at-base;f/=np.linalg.norm(f);r=np.cross(u,f);r/=np.linalg.norm(r)
    return np.concatenate([base,r,np.cross(f,r),f])

FOG=[(130,280,430),(110,230,380),(130,280,430)]
GROUND=([0.,-.022,-.055,-.12],[0,4|2<<5|3<<7,4|2<<5|2<<7,4|2<<5|1<<7,4|2<<5])
def view(t,p,idx,ss=3):
    from rast import render
    return render(t.T,t.C,cam(t,p),FOC,CX,CY,W,H,ss,GROUND[0],GROUND[1],FOG[idx])
SHF=(.60,.80,1.,1.15);FGF=(0,.22,.45,.66)
def idrgb(theme,alt=False):
    """RGB of every possible pixel id"""
    q=theme['alt' if alt else 'day'];M=np.array(q['m'],float);hz=np.array([int(q['sky'][-2][i:i+2],16) for i in(0,2,4)],float)
    o=np.zeros((512,3))
    for i in range(512):
        m=i&31;
        if m<24:c=np.minimum(M[m]*SHF[i>>5&3],255);f=FGF[i>>7];o[i]=c*(1-f)+hz*f
    return o
