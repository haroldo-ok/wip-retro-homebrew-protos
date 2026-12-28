"""The six prerendered 360-degree arenas, their ground, and the title scene."""
import numpy as np
from geo import *
import models as M
def at(b,d,z=0): return (np.sin(b)*d,np.cos(b)*d,z)
def ridge(m,r,d0,d1,h0,h1,n,col,seed,dark=.75):
    "faceted mountain ring"
    R=np.random.RandomState(seed);a=np.linspace(0,2*np.pi,n,endpoint=False)+R.uniform(-.3,.3,n)*2*np.pi/n
    H=R.uniform(h0,h1,n);D=R.uniform(d0,d1,n)
    for i in range(n):
        w=2*np.pi/n*R.uniform(.8,1.25);b=a[i];h=H[i];d=D[i];g=R.uniform(.88,1.1);c=[x*g for x in col]
        top=at(b,d,h);l=at(b-w,d*1.05,-2);rr=at(b+w,d*1.05,-2);f=at(b+w*R.uniform(-.35,.35),d*.78,-2);sh=at(b+w*.45,d,h*R.uniform(.45,.7));sl=at(b-w*.5,d,h*R.uniform(.4,.65))
        m.tri(l,f,sl,c);m.tri(sl,f,top,c);m.tri(top,f,sh,c);m.tri(sh,f,rr,c);m.group()
def put(m,mod,b,d,s,yaw=0): m.add(mod,at(b,d),yaw+b,s)
def tower(m,b,d,w,h,col,win=None,R=None,z=0):
    t=Mesh();t.box(-w/2,w/2,-w/2,w/2,-1,h,col)
    if win:
        for ix in range(int(w//1.6)):
            for iz in range(int(h//2)):
                if R.rand()<.42: x=-w/2+.5+ix*1.6;t.box(x,x+.8,-w/2-.05,-w/2,.8+iz*2,1.7+iz*2,win,1.0)
    m.add(t,at(b,d),b)
def pano(l):
    m=Mesh();R=np.random.RandomState(40+l)
    if l==0:   # Basalt Shelf
        ridge(m,R,150,190,12,26,26,(.42,.25,.45),1);ridge(m,R,95,120,3,9,34,(.35,.2,.28),2)
        v=Mesh();v.prism(0,0,-2,27,30,7,9,(.5,.24,.3));v.prism(0,0,27,27.6,6,5.5,9,(1,.6,.1),1.0);v.tube((3,-7.5,26),(9,-26,1),.7,2.4,4,(1,.45,.08),1.0);m.add(v,at(.35,150))
        for b,s in((2.0,5),(2.25,3.6),(4.4,5.5),(5.3,3)): put(m,M.pylon(),b,85,s,.6)
        m.ball((*at(3.3,420)[:2],62),44,14,10,(1,.8,.35),1.0);m.torus((*at(3.3,420)[:2],62),70,3,(.2,.35,1),26,4,(.95,.65,.55))
        return m
    if l==1:   # Glass Flats
        ridge(m,R,160,200,8,20,22,(.55,.75,.95),3)
        for i in range(30):
            b=R.uniform(0,6.28);d=R.uniform(80,140);put(m,M.shard(),b,d,R.uniform(3,9.5)*d/110,R.uniform(0,6))
        for b in(1.1,3.9): put(m,M.spire(),b,120,11.5)
        m.ball((*at(5.3,500)[:2],85),30,12,8,(.9,.95,1));m.ball((*at(5.75,500)[:2],50),12,10,6,(.8,.7,1))
        return m
    if l==2:   # Foundry Row
        for i in range(44):
            b=i*2*np.pi/44+R.uniform(-.05,.05);k=R.randint(0,5);d=R.uniform(95,135)
            if k==0: put(m,M.stack(),b,d,R.uniform(6,9.5),R.uniform(-.6,.6))
            elif k==1: put(m,M.tank(),b,d,R.uniform(5,8),0)
            elif k==2: tower(m,b,d,R.uniform(9,16),R.uniform(6,12),(.45,.5,.42),(1,.8,.2),R)
            elif k==3:
                t=Mesh();h=R.uniform(16,25)
                for s in(-1,1): t.tube((s*4,0,-1),(s*1.2,0,h),.5,.35,4,(.5,.5,.45))
                for z in np.arange(3,h,4): w=4-2.8*z/h;t.tube((-w,0,z),(w-.5,0,z+3),.3,.3,4,(.5,.5,.45));
                t.box(-2,2,-1,1,h,h+1.2,(1,.4,.1),1.0);m.add(t,at(b,d),b)
            else: 
                t=Mesh();t.tube((-9,0,5),(9,0,5),.9,.9,6,(.6,.58,.4));t.box(-7,-6,-.5,.5,-1,5,(.4,.4,.4));t.box(6,7,-.5,.5,-1,5,(.4,.4,.4));m.add(t,at(b,d),b)
        for b in(.9,1.25,4.0): 
            t=Mesh();t.prism(0,0,-1,14,9,5.5,12,(.62,.62,.55));t.prism(0,0,14,20,5.5,6.6,12,(.62,.62,.55));m.add(t,at(b,120))
        return m
    if l==3:   # Amber Reach
        ridge(m,R,170,200,5,11,20,(.75,.4,.2),5)
        for i in range(15):
            b=i*2*np.pi/15+R.uniform(-.14,.14);d=R.uniform(120,160);w=R.uniform(9,20);h=R.uniform(10,24);n=8
            f=lambda r,z,s:[(np.cos(a+s)*r*(1+.15*np.sin(3*a+i)),np.sin(a+s)*r,z) for a in np.arange(n)*2*np.pi/n]
            t=Mesh();t.loft([f(w*1.5,-1,0),f(w*1.0,h*.45,.05)],(.7,.33,.14));t.loft([f(w,h*.45,.05),f(w*.88,h*.7,.1)],(.95,.55,.25));t.loft([f(w*.9,h*.7,.1),f(w*.82,h,.12)],(.8,.36,.16));m.add(t,at(b,d))
        for b in(1.9,4.95): put(m,M.arch(),b,100,8.5,.3)
        m.ball((*at(.2,500)[:2],70),52,16,10,(1,.92,.6),1.0)
        return m
    if l==4:   # Drowned City
        for i in range(74):
            b=i*2*np.pi/74+R.uniform(-.03,.03);d=R.uniform(95,170);h=R.uniform(6,24)*d/120*(.55+.45*np.cos(2*b)**2)
            tower(m,b,d,R.uniform(6,13),h,(.22,.27,.5),[(1,.85,.35),(.4,.9,1),(1,.5,.6)][R.randint(3)],R)
        for b in(.0,3.2):
            t=Mesh();t.prism(0,0,0,24,3.2,1.4,8,(.4,.45,.7));t.prism(0,0,17,19,6,6,10,(.6,.65,.9));t.prism(0,0,17.6,18.4,6.2,6.2,10,(.4,1,1),1.0);t.prism(0,0,24,31,.4,.05,4,(1,.3,.3),1.0);m.add(t,at(b,130))
        m.ball((*at(1.6,500)[:2],75),46,16,10,(.7,.75,1))
        return m
    # The Axis
    ridge(m,R,150,190,6,18,24,(.45,.12,.16),9)
    for i in range(9):
        b=i*2*np.pi/9+.2;put(m,[M.gate(),M.spire()][i%2],b,115,[9.5,10][i%2],0)
    c=at(0,400);m.torus((c[0],c[1],20),95,9,(0,1,.12),30,5,(.65,.6,.68));m.torus((c[0],c[1],20),74,3,(0,1,.12),30,4,(1,.2,.15),1.0);m.ball((c[0],c[1],20),38,14,10,(1,.55,.2),1.0)
    m.torus((*at(3.14,300)[:2],10),70,4,(.5,1,.4),26,4,(.55,.5,.6))
    return m
# name, sky top, sky horizon, sun dir, sun col, ambient, ground a, ground b, obstacle tint, obstacle ramp (sms rgb)
LV=[dict(n='BASALT SHELF',top=(.1,.0,.25),hor=(.95,.45,.3),sun=(-.6,-.5,.5),sc=(1.05,.75,.6),am=(.4,.3,.5),ga=(.48,.27,.36),gb=(.36,.18,.3),tint=(.85,.5,.6),ramp=[(1,0,1),(2,1,1),(3,2,2)]),
 dict(n='GLASS FLATS',top=(.15,.35,.75),hor=(.85,.97,1),sun=(.6,-.5,.7),sc=(.8,.8,.75),am=(.4,.45,.6),ga=(.75,.88,1),gb=(.6,.76,.95),tint=(.55,.9,1),ramp=[(0,1,2),(1,2,3),(2,3,3)]),
 dict(n='FOUNDRY ROW',top=(.12,.16,.1),hor=(.72,.72,.25),sun=(-.7,-.4,.5),sc=(.9,.85,.55),am=(.32,.36,.32),ga=(.34,.37,.3),gb=(.24,.28,.22),tint=(.8,.85,.5),ramp=[(1,1,0),(2,2,0),(2,2,1)]),
 dict(n='AMBER REACH',top=(.35,.5,.85),hor=(1,.85,.55),sun=(.5,-.7,.6),sc=(1,.85,.65),am=(.4,.32,.36),ga=(.95,.66,.36),gb=(.84,.53,.26),tint=(1,.6,.3),ramp=[(2,1,0),(3,2,0),(3,2,1)]),
 dict(n='DROWNED CITY',top=(.0,.0,.12),hor=(.25,.2,.6),sun=(.7,-.5,.6),sc=(.7,.75,1),am=(.35,.35,.55),ga=(.13,.2,.42),gb=(.08,.12,.32),tint=(.55,.6,1),ramp=[(0,0,2),(1,1,2),(2,2,3)]),
 dict(n='THE AXIS',top=(.05,.0,.05),hor=(.55,.1,.12),sun=(-.4,-.7,.55),sc=(1,.8,.75),am=(.34,.25,.33),ga=(.34,.12,.18),gb=(.22,.06,.12),tint=(.85,.75,.95),ramp=[(1,0,1),(2,1,2),(3,2,3)])]
P=8.0
def ground(l,phase):
    "ring world: everything repeats every 22.5 deg and every P metres, so rotation = scroll and driving = phase"
    v=LV[l];m=Mesh();off=-phase*P/32;st=2*np.pi/16
    kn=np.arange(-1,9)
    for k in range(0,9):
        for q in range(4):
            r0=k*P+off+q*P/4;r1=r0+P/4
            if r1<1.8: continue
            r0=max(r0,1.8);c=v['ga'] if q%2==0 else v['gb']
            for i in range(-6,14):
                a,b=i*st/4,(i+1)*st/4;m.quad(at(a,r0),at(b,r0),at(b,r1),at(a,r1),c)
            m.group()
    R=np.random.RandomState(70+l);items=[(R.uniform(0,st),(i+.5)*P/5,R.uniform(.45,.85),R.uniform(0,6),i) for i in range(5)]
    for k in range(0,4):
        for a,r,s,y,i in items:
            rr=k*P+off+r
            if rr<2.2: continue
            t=Mesh();c=[min(1,x*1.25) for x in v['ga']]
            if l in(0,3): t.prism(0,0,-.02,.26*s,.34*s,.12*s,5,c,rot=y,dx=.05)
            elif l==1: t.prism(0,0,0,.5*s,.13*s,.01,4,(.75,.95,1),rot=y,dx=.1);t.prism(.2,0,0,.28*s,.1,.01,4,(.6,.85,1),dx=.08)
            elif l==2:
                if i%3==0: t.box(-.5,.5,-.3,.3,0,.05,(.6,.6,.45));t.box(-.35,.35,-.18,.18,.05,.06,(.08,.08,.08))
                else: t.box(-.22,.22,-.16,.16,0,.2*s,c,t=.7)
            elif l==4:
                if i%2: t.prism(0,0,0,.01,.6*s,.6*s,8,(.35,.6,.95),.8,sy=.6)
                else: t.box(-.25,.25,-.2,.2,0,.22*s,(.4,.42,.6),t=.6)
            else:
                if i%2: t.prism(0,0,0,.02,.4*s,.4*s,6,(1,.25,.12),.9)
                else: t.prism(0,0,0,.4*s,.25,.02,3,(.6,.4,.55),rot=y)
            for j in(-1,0,1): m.add(t,at(a+j*st,rr),y if l not in(2,) else a+j*st)
    return m
G57="7E1111117E 7F49494936 3E41414122 7F4141221C 7F49494941 7F09090901 3E41495A00 7F0808087F 00417F4100 2040413F01 7F08142241 7F40404040 7F020C027F 7F0408107F 3E4141413E 7F09090906 3E4151215E 7F09192946 4649494931 01017F0101 3F4040403F 1F2040201F 3F4038403F 6314081463 0708700807 6151494543".split()
G57[6]="3E4149497A"
D57="3E5149453E 00427F4000 4261514946 2141454B31 1814127F10 2745454539 3C4A494930 0171090503 3649494936 064949291E".split()
def glyph(ch):
    if ch==' ':return [0]*5
    h=(G57[ord(ch)-65] if ch.isalpha() else D57[ord(ch)-48]);return [int(h[i:i+2],16) for i in range(0,10,2)]
def letters(txt,col,side,depth=.5):
    m=Mesh();x=0
    for ch in txt:
        for cx,b in enumerate(glyph(ch)):
            y=0
            while y<7:
                if b>>y&1:
                    y2=y
                    while y2<7 and b>>y2&1:y2+=1
                    X,z1,z0=x+cx,7-y,7-y2;g=0.02
                    [m.quad((X,0,z),(X+1,0,z),(X+1,0,z+1),(X,0,z+1),col or [(.9,.15,.1),(1,.3,.08),(1,.45,.1),(1,.62,.15),(1,.78,.2),(1,.9,.35),(1,1,.65)][z],.95) for z in range(z0,z1)]
                    for q in(((X,0,z1),(X+1,0,z1),(X+1,depth,z1),(X,depth,z1)),((X,0,z0),(X+1,0,z0),(X+1,depth,z0),(X,depth,z0)),((X,0,z0),(X,0,z1),(X,depth,z1),(X,depth,z0)),((X+1,0,z0),(X+1,0,z1),(X+1,depth,z1),(X+1,depth,z0))): m.quad(*q,side)
                    y=y2
                else:y+=1
        m.group();x+=3.2 if ch==' ' else (5.0 if ch=='I' else 6)
    return m,x-1
