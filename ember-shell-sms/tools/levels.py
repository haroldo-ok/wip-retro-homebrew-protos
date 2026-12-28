import numpy as np, math
from mesh import Mesh
# platform: (z0,z1,xcentre,width,y)   objects: (type,x,z,param)
# types: 0 ember 1 urn 2 beetle(patrol amp) 3 urchin(patrol amp) 4 jelly 5 lantern(checkpoint) 6 gold urn(armour) 7 beacon(goal)
E,U,B,X,J,C,G,W=range(8)
def line(x0,z0,x1,z1,n): return [(E,x0+(x1-x0)*i/(n-1),z0+(z1-z0)*i/(n-1),0) for i in range(n)]
def arc(x,z0,z1): return [(E,x,z0+(z1-z0)*t,int(8*math.sin(math.pi*t)*1.6)) for t in(.2,.5,.8)]
LV=[]
LV.append(dict(name='FROSTLIGHT AQUEDUCT',
 plat=[(0,17,0,5.5,0),(19,28,0,5,0),(28,35,0,5,.5),(37,43,.8,4,.5),(43,51,.8,5,1),(53,56,0,3.4,1),(58,61,-1,3.4,1),(63,76,-1,5,.5),(76,83,-1,5,0),(85,100,0,5.5,0)],
 obj=line(0,9,0,14,4)+[(U,-1.6,12,0),(U,1.6,12,0)]+arc(0,16.6,19.4)+[(B,0,23,1.6),(U,-1.5,26,0),(U,0,26,0),(U,1.5,26,0),(X,0,31.5,1.5)]+arc(.4,34.6,37.4)+
  [(E,-.4,40,0),(E,2,40,0),(G,.8,41.5,0),(C,2.5,45,0),(J,.8,48,1.5)]+arc(.4,50.6,53.4)+[(E,0,54.5,0)]+arc(-.5,55.6,58.4)+[(E,-1,59.5,0)]+arc(-1,60.6,63.4)+
  [(B,-1,67,1.7),(U,-2.7,70,0),(U,.7,70,0),(X,-1,72.5,1.7)]+line(-2.4,74,.4,78,4)+[(B,-1,80,1.6)]+arc(-.5,82.6,85.4)+[(U,-1.5,88,0),(U,1.5,88,0),(W,0,92,0)]))
LV.append(dict(name='EMBER FOUNDRY',
 plat=[(0,15,0,5,0),(17,24,0,5,0),(26,28.5,1,3,.5),(30.5,33,-1,3,1),(35,46,-1,5,1),(46,52,-1,5,.5),(54,57,0,3,.5),(59,62,1.2,3,.5),(64,67,0,3,1),(69,82,0,5,1),(84,100,0,5.5,.5)],
 obj=line(-1.4,8,1.4,12,4)+[(U,0,12.5,0)]+arc(0,14.6,17.4)+[(X,0,20,1.7),(U,-1.6,22.5,0),(U,1.6,22.5,0)]+arc(.5,23.6,26.4)+[(E,1,27.2,0),(E,-1,31.7,0)]+arc(-1,32.6,35.4)+
  [(J,-1,38,1.7),(G,-2.8,40,0),(U,.8,40,0),(B,-1,43,1.8),(C,.7,45,0),(X,-1,49,1.7)]+arc(-.5,51.6,54.4)+[(E,0,55.7,0)]+arc(.6,56.6,59.4)+[(E,1.2,60.5,0)]+arc(.6,61.6,64.4)+[(E,0,65.5,0)]+arc(0,66.6,69.4)+
  [(B,0,73,1.8),(B,0,75.5,1.2),(U,-1.6,77,0),(U,0,77,0),(U,1.6,77,0),(X,0,80,1.8)]+arc(0,81.6,84.4)+[(U,-1.6,88,0),(U,1.6,88,0),(W,0,92,0)]))
LV.append(dict(name='MOONCAP GROTTO',
 plat=[(0,14,0,5.5,0),(14,21,0,5,.5),(23,26,.8,3.2,.5),(28,31,-.8,3.2,1),(33,43,0,5,1.5),(43,50,0,5,1),(52,54.5,1,3,1),(56.5,59,-1,3,1),(61,63.5,1,3,.5),(65.5,75,0,5,.5),(75,82,0,5,0),(84,100,0,5.5,0)],
 obj=line(0,8,0,12,3)+[(U,-1.7,11,0),(U,1.7,11,0),(X,0,17,1.7)]+arc(.4,20.6,23.4)+[(E,.8,24.5,0)]+arc(0,25.6,28.4)+[(E,-.8,29.7,0)]+arc(-.4,30.6,33.4)+[(B,0,36,1.7),(X,0,38,1.4),(U,-1.6,40,0),(G,0,40,0),(U,1.6,40,0),(J,0,42,1.8),(C,1.8,45,0),(B,0,48,1.7)]+
  arc(.5,49.6,52.4)+[(E,1,53.3,0)]+arc(0,54.1,56.9)+[(E,-1,57.8,0)]+arc(0,58.6,61.4)+[(E,1,62.3,0)]+arc(.5,63.1,65.9)+[(X,0,68.5,1.8),(J,0,71,1.8),(U,-1.6,73,0),(U,1.6,73,0),(B,0,78,1.7),(X,0,80,1.2)]+arc(0,81.6,84.4)+[(U,-1.5,88,0),(U,1.5,88,0),(W,0,92,0)]))
import os
LITE=int(os.environ.get('LITE','0'))
STEP=.625 if LITE else .4375;HDZ=7.0;CAMH=3.2;F=160.;HOR=46.;PW,PH=256,168
NSTEP=137 if LITE else 195           # camera steps per level; hero z at step k = k*STEP+HDZ
def smooth(plat,key,sig):
    z=np.arange(-10,115,.1);v=np.zeros_like(z)
    for i,q in enumerate(z):
        best=min(plat,key=lambda p:0 if p[0]<=q<=p[1] else min(abs(q-p[0]),abs(q-p[1])));v[i]=best[key]
    k=np.exp(-.5*(np.arange(-80,81)*.1/sig)**2);k/=k.sum()
    v=np.convolve(np.pad(v,80,'edge'),k,'valid');return lambda q:np.interp(q,z,v)
def campath(l):
    fx,fy=smooth(l['plat'],2,2.2),smooth(l['plat'],4,2.);out=[]
    for k in range(NSTEP):
        z=k*STEP;out.append((round(float(fx(z+HDZ+.5))*.8*256)/256,round((float(fy(z+HDZ+.5))+CAMH)*256)/256,z))
    return np.array(out)
def rgb(h): return np.array([int(h[i:i+2],16)/255 for i in(0,2,4)])
def cliff(m,rng,side,x0,z0,z1,y0,y1,col,col2,amp,snow=None,dz=1.8,dy=1.7,lean=.25):
    zs=np.arange(z0,z1+dz,dz);ys=np.arange(y0,y1+dy,dy)
    P=np.zeros((len(zs),len(ys),3))
    for i,z in enumerate(zs):
        for j,y in enumerate(ys):
            P[i,j]=(side*(x0+(y-y0)*lean*0+max(0,y)*lean+rng.uniform(-amp,amp)),y+rng.uniform(-.4,.4),z+rng.uniform(-.5,.5))
    for i in range(len(zs)-1):
        for j in range(len(ys)-1):
            a,b,c,d=P[i,j],P[i,j+1],P[i+1,j+1],P[i+1,j]
            for T in((a,b,c),(a,c,d)):
                T=np.array(T);n=np.cross(T[1]-T[0],T[2]-T[0])
                if n[0]*side>0:T=T[[0,2,1]];n=-n
                n/=np.linalg.norm(n);cc=col*(1-0)+(col2-col)*rng.random()
                if snow is not None and n[1]>.25: cc=snow
                m.tris(T[None],None,cc)
def lamp(m,x,y,z,post,glow,lc,r=6.5,h=2.2):
    m.box(x-.16,x+.16,y,y+.25,z-.16,z+.16,post);m.box(x-.07,x+.07,y+.25,y+h,z-.07,z+.07,post)
    m.lathe((x,y+h,z),[(.0,0),(.2,.08),(.24,.35),(.12,.55),(0,.62)],glow,6,em=glow*.9);m.lathe((x,y+h+.55,z),[(.3,0),(0,.28)],post,6)
    m.light((x,y+h+.3,z),lc,r)
def gear(m,c,r,th,ax,col,teeth=10,hub=None):
    o=[(1,2),(2,0),(0,1)][ax];n=teeth*4;T=[]
    def pt(rr,a,h): q=[0,0,0];q[ax]=h;q[o[0]]=rr*math.cos(a);q[o[1]]=rr*math.sin(a);return np.array(q)+c
    rs=[r if (k%4)<2 else r*.8 for k in range(n)]
    for k in range(n):
        a,b=2*math.pi*k/n,2*math.pi*(k+1)/n;r0,r1=rs[k],rs[k]
        for s in(-1,1):
            q=[pt(r*.35,a,s*th),pt(r0,a,s*th),pt(r1,b,s*th),pt(r*.35,b,s*th)]
            if s<0:q=q[::-1]
            T+=[(q[0],q[1],q[2]),(q[0],q[2],q[3])]
        for u,v,ra,rb in((a,b,r0,r0),(b,b,r0,rs[(k+1)%n])):
            T+=[(pt(ra,u,-th),pt(rb,v,-th),pt(rb,v,th)),(pt(ra,u,-th),pt(rb,v,th),pt(ra,u,th))]
            T+=[(pt(ra,u,-th),pt(rb,v,th),pt(rb,v,-th)),(pt(ra,u,-th),pt(ra,u,th),pt(rb,v,th))]
    m.tris(np.array(T),None,col);m.lathe(np.array(c)-np.eye(3)[ax]*th*1.4,[(r*.36,0),(r*.36,th*2.8),(0,th*2.8)],col if hub is None else hub,8,ax=ax)
    m.lathe(np.array(c)+np.eye(3)[ax]*th*1.4,[(r*.36,0),(0,-.001)],col if hub is None else hub,8,ax=ax)
def slabs(m,rng,p,cols,depth,cell=1.0,joint=None,bev=.07,edge=None,side=None):
    z0,z1,x,w,y=p;n=max(1,round((z1-z0)/cell));dz=(z1-z0)/n;nx=max(2,round(w/1.35));dx=w/nx
    base=side if side is not None else cols[0]*.7
    m.box(x-w/2+.05,x+w/2-.05,y-depth,y-.12,z0+.05,z1-.05,base,top=base*.5,t=1.)
    for i in range(n):
        for j in range(nx):
            c=cols[int(rng.integers(len(cols)))] if edge is None or 0<j<nx-1 else edge
            m.box(x-w/2+j*dx+.03,x-w/2+(j+1)*dx-.03,y-.35,y,z0+i*dz+.03,z0+(i+1)*dz-.03,c*.85,top=c,bev=bev,t=.8)
def goal(m,p,l,col,glow):
    # beacon dais (the beacon flame itself is a sprite)
    y=l['plat'][-1][4];
    for r,h in((1.5,.12),(1.05,.24)): m.lathe((0,y,93.6),[(r,0),(r,h),(0,h)],col,8)
    m.box(-2.6,-2.1,y,y+4,95,95.5,col,bev=.08);m.box(2.1,2.6,y,y+4,95,95.5,col,bev=.08);m.box(-3,3,y+4,y+4.7,94.8,95.7,col,bev=.1,bottom=True)
    m.lathe((0,y+4.35,94.75),[(.45,0),(.3,-.15),(0,-.2)],glow,6,em=glow,ax=2);m.light((0,y+2.5,92.5),glow*1.6,7)
def aurora():
    pass
def gradsky(stops):
    ys=np.arange(PH);s=np.stack([np.interp(ys,[a for a,_ in stops],[c[k] for _,c in stops]) for k in range(3)],-1)
    return np.repeat(s[:,None],PW,1).astype(np.float32)
def sign(m,t,x,y,z):
    import screens as SC
    q=Mesh();SC.word3d(q,t,y+1.05,.115,rgb('fff070'),rgb('ff9010'),.12)
    w=.115*(sum(len(SC.FT[c].split()[0])+1 for c in t))/2+.25
    for i in range(len(q.p)):
        q.p[i]=q.p[i]+np.array([x,0,z-.12],np.float32)
    m.p+=q.p;m.n+=q.n;m.c+=q.c;m.e+=q.e
    m.box(x-w,x+w,y,y+1.3,z,z+.15,rgb('302860'),bev=.03,bottom=True,t=2)
def level1(signs=True):
    l=LV[0];m=Mesh();rng=np.random.default_rng(5)
    ice=[rgb('8fb8d8'),rgb('9cc6e4'),rgb('84aacc')];snow=rgb('f2f8ff');rock=rgb('48508c');rock2=rgb('6470a8');cr=rgb('30e0d0')
    for p in l['plat']:
        z0,z1,x,w,y=p;slabs(m,rng,p,ice,1.3,1.0,edge=snow)
        k=(z1-z0)
        for zc in np.arange(z0+1,z1-.5,4.5):   # piers dropping into the void
            for s in(-1,1): m.box(x+s*w*.33-.5,x+s*w*.33+.5,y-9,y-1.3,zc-.5,zc+.5,rock2,t=1.6)
        for s in(-1,1):                          # broken parapets with snow caps
            q=z0+rng.uniform(.6,2)
            while q<z1-1.2:
                L_=min(rng.uniform(1.2,2.6),z1-q-.3)
                if rng.random()<.62: m.box(x+s*(w/2-.02)-.17,x+s*(w/2-.02)+.17,y-.2,y+.42,q,q+L_,ice[2]*.8,top=snow,bev=.06)
                q+=L_+rng.uniform(.8,2.4)
    for zc,s in[(11,-1),(16,1),(24,1),(33,-1),(42,1),(49,-1),(65,1),(74,-1),(81,1),(88,-1),(88,1)]:
        p=[p for p in l['plat'] if p[0]<=zc<=p[1]][0];lamp(m,p[2]+s*(p[3]/2-.05),p[4],zc,rgb('4a4468'),rgb('ffc850'),(1.5,.85,.3))
    for zc in(21.5,46.5,69,86):                  # arches
        p=[p for p in l['plat'] if p[0]<=zc<=p[1]][0];x,w,y=p[2],p[3],p[4];c=ice[0]*.85
        for s in(-1,1): m.box(x+s*(w/2+.35)-.45,x+s*(w/2+.35)+.45,y-6,y+3.9,zc-.45,zc+.45,c,bev=.08,t=.9)
        m.box(x-w/2-1.2,x+w/2+1.2,y+3.9,y+4.8,zc-.6,zc+.6,c,top=snow,bev=.1,bottom=True)
        m.lathe((x,y+4.35,zc-.62),[(.36,0),(.2,-.14),(0,-.16)],cr,6,em=cr*.8,ax=2)
        for i in range(7): xx=x-w/2+.3+i*(w-.6)/6;m.spike((xx,y+3.92,zc-.3),(xx,y+3.4-.5*rng.random(),zc-.3),.09,rgb('c8f0ff'),4,rng=rng)
    for s in(-1,1): cliff(m,rng,s,7.4,-2,112,-8,9,rock,rock*1.12,.6,snow=rgb('a8bce8'),dz=4.2,dy=4.2)
    for zc in np.arange(6,108,5.2):              # crystal clusters on ledges
        s=1 if rng.random()<.5 else -1;b=np.array([s*rng.uniform(5.4,6.6),rng.uniform(-3.5,-.5),zc])
        m.lathe(b-[0,5,0],[(1.3,0),(1.0,4.6),(.7,5),(0,5.05)],rock,7)
        for i in range(5): d=np.array([rng.uniform(-.7,.7),rng.uniform(1.2,2.6),rng.uniform(-.5,.5)]);m.spike(b+[d[0]*.4,0,d[2]*.4],b+d,.24,cr if i%2 else rgb('78b8ff'),5,em=cr*.28,rng=rng)
        m.light(b+[0,1.2,-.6],(.1,.75,.7),4.5)
    if signs:
        for t,z,y in(('1 ROLL',11.2,3.5),('2 JUMP',16.3,3.5),('STOMP',46,4.3)): sign(m,t,[p for p in l['plat'] if p[0]<=z<=p[1]][0][2],y,z)
    goal(m,m,l,rgb('7c88b8'),rgb('ffd060'))
    sky=gradsky([(0,rgb('0a0a30')),(26,rgb('20307a')),(46,rgb('4a70c0')),(80,rgb('28407c')),(168,rgb('0c1030'))])
    yy,xx=np.mgrid[0:PH,0:PW]
    for a,b,c0,h in((14,.045,rgb('30d0a0'),9),(24,.03,rgb('4088e0'),7)):
        cy=a+6*np.sin(xx*b+a)+3*np.sin(xx*b*2.3);g=np.exp(-((yy-cy)/h)**2)*(.55+.45*np.sin(xx*.09+a));sky+=(g[...,None]*c0*.6).astype(np.float32)
    r=np.random.default_rng(2)
    for _ in range(34): sky[r.integers(0,34),r.integers(0,PW)]=1
    return m,dict(sun=(-.45,.8,-.5),sunc=(.62,.68,.85),amb=(.5,.58,.85),fog=rgb('4066b0'),f0=8,f1=31,sky=sky)
def level2():
    l=LV[1];m=Mesh();rng=np.random.default_rng(9)
    brass=[rgb('b88840'),rgb('c89848'),rgb('a87838')];iron=rgb('5a4a58');iron2=rgb('443848');lava=rgb('ff7018');cop=rgb('d06a38')
    for p in l['plat']:
        z0,z1,x,w,y=p;slabs(m,rng,p,brass,.9,1.25,edge=rgb('70606c'),side=iron)
        for s in(-1,1):
            m.box(x+s*(w/2)-.09,x+s*(w/2)+.09,y-.3,y+.16,z0,z1,cop,bev=.04)
        for zc in np.arange(z0+.8,z1-.3,3.4): m.box(x-w/2-.15,x+w/2+.15,y-1.4,y-.9,zc-.25,zc+.25,iron);m.lathe((x,y-8,zc),[(.55,0),(.55,6.8)],iron2,8)
        for zc in np.arange(z0+.5,z1-.4,2.5):
            m.light((x-w/2-1.2,y-1.2,zc),(1.1,.38,.08),3.6);m.light((x+w/2+1.2,y-1.2,zc),(1.1,.38,.08),3.6)
    for z in np.arange(-2,112,4):      # molten channel far below
        for x in np.arange(-10,10,2.5):
            c=lava if rng.random()<.6 else rgb('ffb030');m.quad((x,-4.2,z),(x,-4.2,z+4),(x+2.5,-4.2,z+4),(x+2.5,-4.2,z),c*.1,em=c*(.75+.25*rng.random()),t=9)
    for s in(-1,1):
        for z in np.arange(-2,112,4):  # riveted wall bays with columns
            X=s*7.2;a=[(X,-5,z),(X,7.5,z),(X,7.5,z+4),(X,-5,z+4)];a=a if s>0 else a[::-1]
            m.quad(*a,iron2*(.95+.2*rng.random()),t=1.5)
            m.box(min(X,X-s*.9),max(X,X-s*.9),-5,7.5,z-.45,z+.45,iron,t=1.2)
            for yb in(-1.2,2.6): m.box(min(X,X-s*.4),max(X,X-s*.4),yb,yb+.4,z,z+4,cop*.8,t=1.3,bottom=True)
            m.light((s*5.6,-3,z+2),(1.2,.4,.08),6)
            k=rng.random()
            if k<.42: gear(m,(s*6.75,rng.uniform(.6,1.3),z+2),1.35,.14,0,brass[0],10,cop)
            elif k<.62: m.lathe((s*6.6,-5,z+2),[(.45,0),(.45,12.5)],cop,8);m.lathe((s*6.6,.3,z+2),[(.62,0),(.62,.4)],brass[1],8)
            elif k<.8: m.box(*sorted((s*7.15,s*7.0)),-.2,1.9,z+1.1,z+2.9,lava,em=lava*.9,t=.9);m.light((s*6.2,.9,z+2),(1.3,.6,.15),5);[m.box(*sorted((s*7.1,s*6.85)),-.2,1.9,q-.07,q+.07,iron2) for q in(z+1.1,z+1.7,z+2.3,z+2.9)]
    for zc in(10,22,41,49,72,86):
        p=[p for p in l['plat'] if p[0]<=zc<=p[1]][0];x,y=p[2],p[4]
        m.box(-7.2,7.2,y+4.2,y+4.9,zc-.35,zc+.35,iron,t=1.2,bottom=True);gear(m,(x,y+4.5,zc-.6),1.05,.14,2,brass[1],9,cop)
        for s in(-1,1): m.lathe((x+s*3,y+4.2,zc),[(.05,0),(.05,-.8)],iron2,4);m.lathe((x+s*3,y+3.0,zc),[(.0,0),(.28,.1),(.28,.35),(.1,.5)],rgb('ffd070'),6,em=rgb('ffc050')*.9);m.light((x+s*3,y+2.9,zc),(1.3,.85,.4),6)
    goal(m,m,l,rgb('8a6a50'),rgb('ffd060'))
    sky=gradsky([(0,rgb('180818')),(30,rgb('4a1820')),(46,rgb('a04020')),(70,rgb('c05018')),(168,rgb('601808'))])
    return m,dict(sun=(.35,.9,-.4),sunc=(.62,.5,.42),amb=(.52,.4,.46),fog=rgb('98401c'),f0=12,f1=36,sky=sky)
def shroom(m,b,h,r,cap,rng,glow=.4,lc=None):
    b=np.array(b,float);m.lathe(b,[(r*.3,0),(r*.17,h*.5),(r*.22,h)],rgb('d8c8e8'),7)
    m.lathe(b+[0,h,0],[(r*.2,-.02),(r*.95,-r*.12),(r,.02)],rgb('f0d0f0'),10,em=cap*glow*.8);m.lathe(b+[0,h,0],[(r,.02),(r*.86,r*.34),(r*.5,r*.58),(0,r*.66)],cap,10,em=cap*glow*.45)
    for k in range(5):
        a=k*1.256+rng.random();q=b+[r*.68*math.cos(a),h+r*.49,r*.68*math.sin(a)];m.lathe(q-[0,.05,0],[(r*.15,0),(r*.1,.07),(0,.09)],rgb('fff0c0'),5,em=np.array([.2,.2,.15]))
    m.light(b+[0,h-.35*r-.15,-.2],lc if lc is not None else cap*1.0,r*4+1.5)
def level3():
    l=LV[2];m=Mesh();rng=np.random.default_rng(21)
    st=[rgb('7a8a70'),rgb('88987c'),rgb('6c7c68')];moss=rgb('58a850');rock=rgb('4c3868');rock2=rgb('684c84');pk=rgb('e84898');cy=rgb('38c8d8');vi=rgb('9058e0')
    for p in l['plat']:
        z0,z1,x,w,y=p;slabs(m,rng,p,st,1.0,1.15,edge=moss,side=rock2,bev=.1)
        m.lathe((x,y-8,(z0+z1)/2),[(.8,0),(1.4,5),(w*.42,7)],rock2,8)
        for zc in np.arange(z0+1.2,z1-1,5): m.lathe((x,y-8,zc),[(.9,0),(1.1,5),(w*.42,7)],rock2,7)
        for zc in np.arange(z0+.6,z1-.4,1.7):
            for s in(-1,1):
                if rng.random()<.5: shroom(m,(x+s*(w/2-.12),y,zc),rng.uniform(.25,.55),rng.uniform(.18,.32),[pk,cy,vi][int(rng.integers(3))],rng,.55,np.array([.0,.0,.0]))
    for s in(-1,1): cliff(m,rng,s,6.6,-2,112,-7,9,rock,rock2,.9,lean=-.33,dz=2.6,dy=2.6)
    for z in np.arange(-2,112,6): m.quad((-9,-4.5,z),(-9,-4.5,z+6),(9,-4.5,z+6),(9,-4.5,z),rgb('103848'),em=rgb('0a5060')*(.8+.3*rng.random()),t=9)
    for zc in np.arange(5,108,4.3):
        s=1 if int(zc*7)%2 else -1;c=[pk,cy,vi][int(rng.integers(3))]
        shroom(m,(s*rng.uniform(4.6,5.5),-4.5,zc),rng.uniform(4.6,7.6),rng.uniform(1.0,1.7),c,rng)
        shroom(m,(-s*rng.uniform(4.3,5.6),-4.5,zc+2),rng.uniform(2.5,4.2),rng.uniform(.6,1.0),[cy,pk,vi][int(rng.integers(3))],rng)
    for i in range(70):
        b=np.array([rng.uniform(-5.5,5.5),7.8,rng.uniform(4,108)]);m.spike(b,b-[0,rng.uniform(1.2,2.8),0],rng.uniform(.25,.6),rock2,6,rng=rng,mid=.15)
    goal(m,m,l,rgb('8a7aa8'),rgb('ffd060'))
    sky=gradsky([(0,rgb('100820')),(30,rgb('281848')),(48,rgb('3c3070')),(80,rgb('204060')),(168,rgb('081828'))])
    return m,dict(sun=(-.3,.85,-.5),sunc=(.5,.5,.6),amb=(.55,.5,.75),fog=rgb('38306c'),f0=10,f1=34,sky=sky)
BUILD=[level1,level2,level3]
