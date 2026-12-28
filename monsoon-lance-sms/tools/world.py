import numpy as np, ctypes, os, math, random
L=ctypes.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)),'rast.so'))
def rast(q,c,cam,W=256,H=192,bg=2):
    out=np.full((H,W),bg,np.uint8);z=np.zeros((H,W),np.float32)
    q=np.ascontiguousarray(q,np.float32);c=np.ascontiguousarray(c,np.uint8);cam=np.array(cam,np.float32)
    P=lambda a:a.ctypes.data_as(ctypes.c_void_p)
    L.render(P(q),P(c),len(c),P(cam),W,H,P(out),P(z));return out,z
def rgb(r,g,b):return r|g<<2|b<<4
# index meaning: 0 black 1 sky 2 horizon 3 haze light 4 haze dark 5 water/ground 6 its highlight 7 quay 8 road
# 9/10/11 building A light/mid/dark 12/13 building B light/mid 14 glass 15 accent
PAL=[
 [(0,0,0),(1,2,3),(2,3,3),(1,2,2),(1,1,2),(0,1,2),(0,2,2),(2,2,2),(1,1,1),(3,3,3),(2,2,3),(0,0,1),(3,2,1),(2,1,1),(0,2,3),(3,3,0)],
 [(0,0,0),(3,1,0),(3,2,1),(3,2,2),(2,1,1),(2,1,0),(3,2,0),(2,2,1),(1,1,0),(3,3,2),(2,1,2),(1,0,0),(3,1,1),(2,0,0),(0,2,2),(3,3,3)],
 [(0,0,0),(0,0,1),(1,0,2),(1,1,2),(0,0,2),(0,0,1),(0,1,2),(1,1,1),(1,0,1),(2,2,3),(1,1,3),(0,0,0),(2,1,3),(1,0,1),(3,1,2),(0,3,3)],
 [(0,0,0),(0,1,2),(3,2,2),(2,2,2),(1,1,2),(2,2,3),(3,3,3),(1,1,2),(0,1,1),(3,3,3),(1,2,2),(0,0,1),(3,1,1),(2,0,1),(3,2,0),(3,0,0)],
 # intro: storm at dusk, hangar, dawn
 [(0,0,0),(0,0,1),(1,1,2),(1,1,1),(0,1,1),(0,0,1),(0,1,2),(1,1,1),(0,0,0),(2,2,3),(1,1,2),(0,0,1),(2,1,1),(1,0,0),(3,3,1),(3,0,0)],
 [(0,0,0),(0,0,0),(0,0,0),(0,1,2),(0,0,1),(1,1,2),(2,2,3),(3,2,0),(1,1,1),(3,3,3),(2,2,2),(0,0,0),(1,2,0),(0,1,0),(0,3,3),(2,3,0)],
 [(0,0,0),(1,1,3),(3,2,1),(2,1,2),(1,1,2),(0,1,2),(3,2,1),(3,2,0),(1,1,1),(3,3,3),(2,2,2),(0,0,1),(1,2,0),(0,1,0),(0,3,3),(2,3,0)],
]
HZ1=np.array([4,1,2,3,4,5,5,3,4,3,3,4,3,4,3,3],np.uint8)
HZ2=np.array([3,1,2,3,3,3,3,3,3,3,3,3,3,3,3,3],np.uint8)
A=(9,10,10,11);B=(12,13,12,11);Q=(7,8,8,11);ROCK=(12,13,12,11);ICE=(9,10,3,4)
CAMH=320.;PY=112     # overhead camera height above ground, screen row straight below it
TOPSTEP=5            # ground pixels between pre-rendered overhead frames
N_T=18;N_C=(236,236,250,280);STEP=14
class World:
    def __init__(s,lv):
        s.lv=lv;s.q=[];s.c=[];s.g=[];s.anch=[];s.grp=-1e9;s.r=random.Random(40+lv)
        s.k1=5;s.k2=2
        s.y1=96+224*s.k1                     # ground point under the camera when overhead 1 ends
        s.c0=s.y1
        s.build()
        s.Q=np.array(s.q,np.float32);s.C=np.array(s.c,np.uint8)
        s.G=np.array(s.g);s.lo=s.Q[:,:,1].min(1);s.hi=s.Q[:,:,1].max(1)
    def quad(s,a,b,c,d,col):s.q.append((a,b,c,d));s.c.append(col);s.g.append(s.grp)
    def mark(s,x,y,z):
        if z>96:s.flat(x-3,x+3,y-9,y+9,z+2,15);s.flat(x-9,x+9,y-3,y+3,z+2,15)
    def flat(s,x0,x1,y0,y1,z,col):s.quad((x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z),col)
    def box(s,x0,x1,y0,y1,z0,z1,m,win=0,under=False,roof=None):
        s.flat(x0,x1,y0,y1,z1,m[0])
        s.quad((x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1),m[1])
        s.quad((x0,y0,z0),(x0,y1,z0),(x0,y1,z1),(x0,y0,z1),m[3])
        s.quad((x1,y0,z0),(x1,y1,z0),(x1,y1,z1),(x1,y0,z1),m[2])
        if under:s.flat(x0,x1,y0,y1,z0,11)
        if win:
            z=z0+win*.6
            while z+win*.4<z1:
                h=win*.4
                s.quad((x0+6,y0-1,z),(x1-6,y0-1,z),(x1-6,y0-1,z+h),(x0+6,y0-1,z+h),14)
                if x0>=0:s.quad((x0-1,y0+6,z),(x0-1,y1-6,z),(x0-1,y1-6,z+h),(x0-1,y0+6,z+h),14)
                else:s.quad((x1+1,y0+6,z),(x1+1,y1-6,z),(x1+1,y1-6,z+h),(x1+1,y0+6,z+h),14)
                z+=win
        if roof is not None and x1-x0>=40 and y1-y0>=40:
            s.flat(x0+8,x1-8,y0+8,y1-8,z1+1,roof)
    def prism(s,cx,cy,r,z0,z1,m,n=8,r2=None,ph=0):
        r2=r if r2 is None else r2;P=[]
        for i in range(n):
            a=ph+math.tau*(i+.5)/n;P.append((math.cos(a),math.sin(a)))
        for i in range(n):
            a=P[i];b=P[(i+1)%n];nx=a[0]+b[0];ny=a[1]+b[1]
            if ny<.9:
                col=m[1] if ny<-1.3 else (m[2] if nx>0 else m[3])
                s.quad((cx+a[0]*r,cy+a[1]*r,z0),(cx+b[0]*r,cy+b[1]*r,z0),(cx+b[0]*r2,cy+b[1]*r2,z1),(cx+a[0]*r2,cy+a[1]*r2,z1),col)
        for i in range(1,n-1,2):
            p=[P[0],P[i],P[i+1],P[min(i+2,n-1)]]
            s.quad(*[(cx+u*r2,cy+v*r2,z1) for u,v in p],m[0])
    # corridor centre line for the chase
    def cx(s,y):
        a=s.c0+500;b=s.c0+N_C[s.lv]*STEP-300
        if y<a or y>b:return 0.
        t=(y-a)/(b-a);return 170*math.sin(t*math.tau*(1.5 if s.lv!=1 else 2.0))*min(1,4*t,4*(1-t))
    def adv(s,i):
        """distance flown after i reel frames: 7 -> 14 units per frame and back"""
        n=N_C[s.lv];f=lambda k:TOPSTEP*k+(STEP-TOPSTEP)*k*k/2/N_T
        if i<=N_T:return f(i)
        if i<=N_T+n:return f(N_T)+(i-N_T)*STEP
        return 2*f(N_T)+n*STEP-f(2*N_T+n-i)
    def build(s):
        r=s.r;lv=s.lv
        s.chend=s.c0+s.adv(N_T*2+N_C[lv])
        s.y2=s.chend;s.y3=s.y2+224*s.k2
        end=s.y3+1300
        y=-200
        while y<end:
            s.flat(-1400,1400,y,y+200,0,5);y+=200
        # surface streaks (waves / dunes / lit seams)
        y=-160
        while y<end:
            if s.y3-125<y<s.y3+300:y+=8;continue
            for _ in range(2):
                x=r.randrange(-15,14)*8+s.cx(y);w=r.choice((24,32,48));s.flat(x,x+w,y,y+8,.6,6)
            y+=40 if y<s.y1 or y>s.y2-200 else 56
        s.overhead(-120,s.y1+100,True)
        s.canyon(s.y1+230,s.y2-330)
        s.overhead(s.y2-90,s.y3-290,False)
        s.boss(s.y3)
        for y in range(int(s.y3)+260,int(s.y3)+1200,160):
            for sd in(-1,1):s.box(*sorted((sd*130,sd*230)),y,y+90,0,120,A if sd>0 else B)
    def overhead(s,y0,y1,first):
        r=s.r;lv=s.lv;y=y0;i=0
        side=lambda sd,a,b:sorted((sd*a,sd*b))
        while y<y1:
            i+=1
            if lv==0:
                s.box(-176,-88,y,y+192,0,4,Q);s.box(88,176,y,y+192,0,4,Q)
                for sd in(-1,1):
                    k=(i+(sd>0))%3
                    if k==0:s.box(*side(sd,104,176),y+8,y+88,4,150,A,30,roof=10);s.mark(sd*122,y+48,150);s.box(*side(sd,100,150),y+112,y+176,4,70,B,roof=13)
                    elif k==1:s.box(*side(sd,96,160),y+24,y+160,4,95,B,30,roof=13)
                    else:
                        for d in(30,110):s.prism(sd*116,y+d+16,24,4,80,A)
                if i%2==0:       # elevated crossing on piers
                    for x in(-56,40):s.box(x,x+16,y+92,y+108,0,56,Q)
                    s.box(-170,170,y+84,y+116,56,66,Q,under=True);s.flat(-170,170,y+98,y+102,67,15)
                else:            # tower island in mid channel
                    x=-60 if i%4==1 else 20
                    s.box(x-8,x+48,y+56,y+128,0,4,Q);s.box(x,x+40,y+64,y+112,4,125,A if i%4==1 else B,30,roof=10 if i%4==1 else 13);s.mark(x+20,y+88,125)
            elif lv==1:
                for sd in(-1,1):
                    k=(i+(sd>0)*2)%3
                    s.prism(sd*128,y+50,56,0,100+25*k,ROCK,7,38,ph=k)
                    if k!=1:s.prism(sd*124,y+148,40,0,80,ROCK,6,26,ph=.4)
                    else:s.prism(sd*104,y+146,22,0,70,A)
                if i%2:
                    s.box(-170,170,y+100,y+112,60,72,A,under=True)
                    for x in(-52,40):s.box(x,x+12,y+100,y+112,0,60,B)
                    s.prism(0,y+44,26,0,90,A)
                else:
                    x=-52 if i%4 else 8
                    s.box(x,x+44,y+52,y+108,0,70,(9,10,10,11),roof=7);s.prism(x+22,y+80,12,70,130,B);s.mark(x+22,y+80,130)
            elif lv==2:
                s.box(-176,-72,y,y+192,0,6,Q);s.box(72,176,y,y+192,0,6,Q)
                for sd in(-1,1):
                    s.flat(*side(sd,76,80),y,y+192,7,15)
                    k=(i+(sd>0))%3
                    if k==0:s.prism(sd*112,y+50,34,6,160,A,6,22);s.box(*side(sd,92,150),y+112,y+176,6,80,B,roof=13)
                    elif k==1:s.box(*side(sd,92,150),y+16,y+104,6,130,A,32,roof=10);s.prism(sd*108,y+148,22,6,90,B)
                    else:s.box(*side(sd,96,160),y+16,y+168,6,110,B,32,roof=13)
                if i%2==0:
                    s.box(-170,170,y+84,y+112,60,70,A,under=True);s.flat(-170,170,y+96,y+100,71,15)
                else:s.prism(-28 if i%4==1 else 28,y+90,26,0,120,A,6,18);s.mark(-28 if i%4==1 else 28,y+90,120)
            else:
                for sd in(-1,1):
                    k=(i+(sd>0))%3
                    s.prism(sd*132,y+52,56,0,(140,90,60)[k],ICE,6,(30,40,46)[k],ph=k*.7)
                    if k==0:s.mark(sd*126,y+52,140)
                    if k!=2:s.prism(sd*122,y+146,34,0,70,ICE,5,20,ph=.3)
                    else:s.box(*side(sd,92,140),y+124,y+168,0,56,B,roof=13);s.prism(sd*116,y+146,14,56,84,A)
                if i%2==0:       # dam wall across the channel, with a radar mast
                    s.box(-176,176,y+84,y+106,0,64,A);s.flat(-176,176,y+92,y+98,65,8)
                    x=-40 if i%4==0 else 36;s.prism(x,y+95,11,64,135,B);s.mark(x,y+95,135)
                else:
                    x=36 if i%4==1 else -36
                    s.prism(x,y+80,30,0,20,Q);s.prism(x,y+80,22,20,60,A,8,10)
            y+=192
    def canyon(s,y0,y1):
        r=s.r;lv=s.lv;y=y0;i=0;s.obst=[];gid=0
        last=y1-300 if lv!=3 else s.c0+s.adv(N_T+118)     # clear air for the carrier
        while y<y1:
            i+=1;c=s.cx(y+70)
            for sd in(-1,1):
                g=118+r.choice((0,0,16));m=A if (i+(sd>0))%2 else B
                x0=c+sd*g
                if lv==0:
                    h=r.choice((130,180,240,300));s.box(*sorted((x0,x0+sd*110)),y,y+130,0,h,m,60)
                    s.box(*sorted((x0-sd*16,x0)),y,y+168,0,10,Q)
                    if h<200:s.box(*sorted((x0+sd*120,x0+sd*210)),y+20,y+150,0,h+130,m)
                elif lv==1:
                    h=r.choice((150,200,260));s.prism(x0+sd*66,y+70,96,0,h,ROCK,6,66,ph=r.random())
                    if i%4==0:s.prism(x0+sd*10,y+150,18,0,90,A,6)
                elif lv==2:
                    h=r.choice((180,260,340))
                    s.box(*sorted((x0,x0+sd*100)),y,y+150,0,h,m,96)
                    if i%2:s.box(*sorted((x0-sd*10,x0)),y,y+24,0,h+30,A)
                else:
                    h=r.choice((130,190,250));s.prism(x0+sd*70,y+70,100,0,h,ICE,5,58,ph=r.random()*.6)
                    if i%3==0:s.box(*sorted((x0-sd*4,x0+sd*50)),y+130,y+165,0,120,B,40)
                # gun emplacement bolted to the wall
                if i>3 and (i*2+(sd>0))%5==0 and gid<40:
                    gx=x0-sd*12;z=r.choice((70,95,140));s.box(gx-10,gx+10,y+56,y+76,z-12,z-3,Q,under=True)
                    s.anch.append((1,(gx,y+54,z+6)))
            if i%3==2 and y<last:
                k=s.r.choice((0,1,2,3,4)) if i>3 else 0
                yy=y+140;s.grp=yy;x=s.cx(yy)
                if k==0:s.box(x-140,x+140,yy,yy+26,138,166,Q if lv!=1 else A,under=True)
                elif k==1:s.box(x-140,x+140,yy,yy+26,34,62,A,under=True)
                elif k==2:s.box(x-86,x-42,yy,yy+40,0,230,B,60)
                elif k==3:s.box(x+42,x+86,yy,yy+40,0,230,A,60)
                else:s.box(x-18,x+18,yy,yy+36,0,150,B,50)
                if k<2:
                    z=(152 if k==0 else 48)
                    s.quad((x-110,yy-1,z-4),(x+110,yy-1,z-4),(x+110,yy-1,z+4),(x-110,yy-1,z+4),15)
                    s.anch.append((0,(x+(48 if i%2 else -48),yy+8,(172 if k==0 else 68))))
                s.obst.append((yy,k));s.grp=-1e9
            y+=168
    def carrier(s,x,y,z):
        """storm carrier: broad flying wing with two ring engines, nose pointing +y"""
        s.box(x-22,x+22,y-34,y+44,z-10,z+14,A,roof=10)
        s.box(x-14,x+14,y+44,y+62,z-6,z+8,B)
        for sd in(-1,1):
            s.box(*sorted((x+sd*22,x+sd*64)),y-14,y+24,z-5,z+7,B)
            s.prism(x+sd*76,y+4,26,z-12,z+12,A,8);s.prism(x+sd*76,y+4,17,z+12,z+14,(8,8,8,8),8)
            s.quad((x+sd*66,y-23,z-7),(x+sd*86,y-23,z-7),(x+sd*86,y-23,z+7),(x+sd*66,y-23,z+7),15)
            s.box(*sorted((x+sd*12,x+sd*18)),y-34,y-14,z+14,z+34,B)
        s.quad((x-12,y-35,z-6),(x+12,y-35,z-6),(x+12,y-35,z+8),(x-12,y-35,z+8),14)
    def carrier_at(s,i):
        """carrier position for reel frame i (mission 4), or None"""
        a=N_T+128;b=N_T+N_C[3]-26
        if i<a or i>b+26:return None
        cy=s.c0+s.adv(i)-200                       # camera plane
        t=i-a;dep=1100-(1100-430)*min(1,t/26.)**.6
        if i>b:dep+=(i-b)**2*2.2
        w=min(1,t/40.)*(1 if i<b else max(0,1-(i-b)/14))
        y=cy+dep;return(s.cx(y)*.8+s.cx(cy+200)*.2+34*w*math.sin(t*.085),y,122+26*w*math.sin(t*.13+1))
    def boss(s,yc):
        """boss craft over open ground: the whole layer slides, so it can really move"""
        lv=s.lv;y=yc+16
        s.turrets=[]
        T=lambda x,yy,z:s.turrets.append((round(128+CAMH*x/(CAMH-z)),round(PY-(yy-yc)*CAMH/(CAMH-z))))
        if lv==0:
            s.box(-94,-50,y-20,y+76,0,24,A,roof=10);s.box(50,94,y-20,y+76,0,24,A,roof=10)
            s.box(-50,50,y+8,y+58,0,32,B,roof=13);s.prism(0,y+33,24,32,44,A,8)
            s.box(-80,-66,y+50,y+68,24,60,B);s.box(66,80,y+50,y+68,24,60,B)
            for x in(-72,72):T(x,y-4,24);T(x,y+32,24)
            T(0,y+33,44)
        elif lv==1:
            s.box(-52,52,y-6,y+68,0,36,A,roof=7)
            for sx in(-1,1):
                for yy in(y-20,y+44):s.box(*sorted((sx*52,sx*80)),yy,yy+16,0,20,B);s.prism(sx*78,yy+8,18,0,28,A,8)
            for x in(-34,34):s.prism(x,y+56,12,36,72,B)
            s.prism(0,y+28,24,36,48,B,8)
            for sx in(-1,1):T(sx*78,y-12,28);T(sx*78,y+52,28)
            T(0,y+28,48)
        elif lv==2:
            s.prism(0,y+24,84,0,20,Q,12);s.prism(0,y+24,66,20,36,A,12);s.prism(0,y+24,28,36,56,B,8)
            for sx in(-1,1):T(sx*45,y-6,36);T(sx*45,y+50,36)
            T(0,y+24,56)
        else:
            s.carrier(0,y+14,40)
            T(-76,y+18,54);T(76,y+18,54);T(-42,y+18,47);T(42,y+18,47);T(0,y+16,54)
    def project(s,cam,p):
        x0,cy,cz,pit,yaw,D,f,cx,cyy=cam[:9]
        cp,sp,cw,sw=math.cos(pit),math.sin(pit),math.cos(yaw),math.sin(yaw)
        F=(sw*cp,cw*cp,-sp);Rr=(cw,-sw,0);U=(sw*sp,cw*sp,cp)
        d=[p[k]-(x0,cy,cz)[k]+F[k]*D for k in range(3)]
        dot=lambda a:sum(u*v for u,v in zip(a,d));z=dot(F)
        return (dot(Rr)/z*f+cx,cyy-dot(U)/z*f,z) if z>50 else None
    def view(s,cam,lo,hi,hz=0,cut=None,H=192,extra=None):
        m=(s.hi>=lo)&(s.lo<=hi)
        if cut is not None:m&=~((s.G>-1e8)&(s.G<cut))
        Q_,C_=s.Q[m],s.C[m]
        if extra:Q_=np.concatenate([Q_,extra[0]]);C_=np.concatenate([C_,extra[1]])
        o,z=rast(Q_,C_,cam,H=H)
        d=1/np.maximum(z,1e-6)
        h=(d>470+hz)&(d<=800+hz);o[h]=HZ1[o[h]]
        h=(d>800+hz);o[h]=HZ2[o[h]]
        o[z<1/1250.]=2
        sky=z<=0;yy=np.arange(H)[:,None]*np.ones((1,256),int)
        o[sky&(yy<40)]=1
        return o,d
    def top(s,yp,y0=0,H=192):
        """true perspective, looking straight down at ground point yp; image starts at screen row y0"""
        return s.view([0,yp,0,math.pi/2,0,CAMH,CAMH,128,PY-y0,40,0,0,0,0,0],yp-420,yp+420,H=H)
    def frame(s,i):
        """reel frame i of 0..N_T+N_C+N_T: tilt down, chase, tilt back up"""
        n=N_C[s.lv];tot=N_T*2+n
        t=i/N_T if i<N_T else (tot-i)/N_T if i>=N_T+n else 1
        u=t*t*(3-2*t);cy=s.c0+s.adv(i)
        pitch=math.radians(90+(8-90)*u);D=CAMH+(200-CAMH)*u
        x=s.cx(cy);yaw=math.atan2(s.cx(cy+150)-x,150)*.55 if t==1 else 0
        cam=[x,cy,100*u,pitch,yaw,D,D,128,PY,120 if t==1 else 40,0,0,0,0,0];ex=None;extra=[]
        if s.lv==3:
            q=s.carrier_at(i)
            if q:
                n0=len(s.q);s.grp=-1e9;s.carrier(*q);ex=(np.array(s.q[n0:],np.float32),np.array(s.c[n0:],np.uint8))
                del s.q[n0:],s.c[n0:],s.g[n0:]
                extra=[(2,(q[0]-76,q[1]-24,q[2]),60),(2,(q[0]+76,q[1]-24,q[2]),61),(3,(q[0],q[1]-36,q[2]+1),62)]
        o,d=s.view(cam,cy-400,cy+1300,(D-200)*1.1,cy-50 if t==1 else None,extra=ex)
        # gun positions, in units of the craft's own depth plane, for the ones in clear sight
        s.guns=[]
        if t==1:
            L=[(k,p,j) for j,(k,p) in enumerate(s.anch[:60]) if cy-20<p[1]<cy+700]+extra
            for k,p,j in L:
                v=s.project(cam,p)
                if not v:continue
                sx,sy,z=v
                if not(178<z<860 and 6<sx<250 and 14<sy<180):continue
                if k<2 and d[int(sy),int(sx)]<z-22:continue
                X=round((sx-128)*z/200);Y=round((sy-84)*z/200)
                if abs(X)<126 and -84<=Y<100:s.guns.append((z,k<<6|j,X,Y,int(z)>>3))
            s.guns=sorted(s.guns)[:3]
        return o,d
def show(idx,lv):
    p=np.array(PAL[lv],np.uint8)*85;return p[idx]
