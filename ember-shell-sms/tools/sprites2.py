# v2 sprites: bosses, chasers, hazards, slabs, cart, dust, projectiles
from sprites import *
from levels import lamp
def golem(ph,mode=0):   # Rimeback: faces the camera (-z). mode 1 = throwing, 2 = dazed
    m=Mesh();rg=np.random.default_rng(4);ice,ice2,sn,cr=rgb('5878e0'),rgb('90a8ff'),WHT,rgb('10d0d0');s=math.cos(ph);sq=.14 if mode==2 else 0
    def rock(c,r,col,k): 
        n=8;m.ellipsoid(c,r,col,nu=n,nv=5,R=rot(1,k)@rot(0,k*.7))
    rock((0,.85-sq,0),(.62,.62,.5),ice,1);rock((0,1.18-sq,.1),(.72,.42,.5),ice2,2);rock((0,1.62-sq*1.6,-.16),(.36,.32,.34),ice2,.6);m.ellipsoid((0,1.86-sq*1.6,-.08),(.32,.13,.3),sn)
    for q in(-1,1):
        rock((q*.36,.2+max(0,q*s)*.2,-.05),(.27,.24,.33),ice,q);a=1.0 if mode==1 else -.3*q*s;y=1.0+a*.75-sq
        rock((q*.82,1.08+a*.25-sq,-.1),(.24,.26,.24),ice,q*2);rock((q*(.95-.2*(mode==1)),y-.22+(.35 if mode==1 else 0),-.25),(.29,.27,.29),ice2,q*3)
        m.ellipsoid((q*.14,1.66-sq*1.6,-.47),(.085,.07 if mode!=2 else .025,.05),cr if mode!=2 else BLK,em=cr*.8 if mode!=2 else None)
        for k in range(3): m.spike((q*(.35+.17*k),1.42-.09*k-sq,.2),(q*(.5+.28*k),2.0-.22*k-sq,.35),.12,cr,5,em=cr*.25)
    m.ellipsoid((0,1.45-sq*1.6,-.46),(.15,.04 if mode!=1 else .09,.05),BLK);return m
def cogling(ph,mode=0):  # Grand Cogling: brass beetle seen head-on
    m=Mesh();s=math.sin(ph);y=.12 if mode!=2 else -.05
    m.ellipsoid((0,.85+y,.1),(.92,.72,.7),BR,nu=20,nv=12,colf=lambda d,C:(C.__setitem__(np.abs(d[:,0])<.07,BR2*.5),C)[1]);m.ellipsoid((0,.62+y,-.55),(.5,.42,.36),BR2)
    for q in(-1,1):
        e=rgb('ff3008') if mode!=2 else rgb('505060');m.ellipsoid((q*.24,.74+y,-.84),(.15,.16 if mode!=2 else .06,.08),e,em=e*.6 if mode!=2 else None)
        g=.18 if mode==1 else 0;m.spike((q*.22,.42+y,-.85),(q*(.62-g),.18+y+g,-1.25),.13,rgb('b0b0c0'),5);m.spike((q*.2,1.0+y,-.7),(q*.55,1.5+y+.05*s,-.9),.05,BR2,4)
        for k in range(3): m.spike((q*.6,.6+y,-.3+.35*k),(q*(1.15+.05*k),.03+max(0,s*(1 if k%2 else -1)*q)*.2,-.4+.4*k),.12,rgb('585870'),4)
    g=Mesh();gear(g,(0,0,0),.62,.09,2,rgb('ffd850'),9,rgb('e06020'));R=rot(2,ph/2 if mode!=2 else .3);p=np.concatenate(g.p)@R.T+np.array([0,1.55+y,.1]);m.tris(p,None,np.concatenate(g.c));return m
def queen(ph,mode=0):   # Queen Lumina: crowned jelly
    m=Mesh();s=math.sin(ph);q=1+.06*s;y=1.35 if mode!=2 else .75;pk,cy=rgb('e060ff'),rgb('60ffff')
    m.ellipsoid((0,y,0),(.86*q,.66/q,.8*q),rgb('9040f0'),nu=22,nv=14,cut=lambda d:d[:,1]>-.25,em=(.12,.02,.2),colf=lambda d,C:(C.__setitem__((np.sin(np.arctan2(d[:,2],d[:,0])*6)>.35)&(d[:,1]<.55),pk),C)[1]);m.ellipsoid((0,y-.14,0),(.78*q,.16,.72*q),cy)
    for k in range(7):
        a=(k-3)*.42;m.spike((.42*math.sin(a),y+.52,-.42*math.cos(a)+.1),(.55*math.sin(a),y+(1.05 if k%2 else .85),-.5*math.cos(a)+.1),.1,rgb('ffe020'),4,em=(.2,.15,0))
    for k in range(8):
        a=k*math.pi/4
        for j in range(5 if mode!=2 else 2): m.ellipsoid((.55*math.cos(a)+.08*math.sin(ph+j+k),y-.32-.17*j,.5*math.sin(a)),(.09,.12,.09),cy if j%2 else pk,nu=8,nv=6,em=(.05,.1,.1))
    for z in(-1,1): m.ellipsoid((z*.3,y+.06,-.76),(.12,.17 if mode!=2 else .05,.06),WHT);m.ellipsoid((z*.28,y+.03,-.82),(.06,.1 if mode!=2 else .03,.04),BLK)
    if mode==1: m.ellipsoid((0,y-.16,-.8),(.14,.1,.05),BLK)
    return m
BOSS=[golem,cogling,queen]
def jet(sk,k):
    c=[(rgb('ffffff'),rgb('90a8ff'),rgb('10c0c0')),(rgb('ffff20'),rgb('ffa000'),rgb('ff4000')),(rgb('fff0a0'),rgb('c060ff'),rgb('6020c0'))][sk]
    m=Mesh();rg=np.random.default_rng(k)
    if k==0: hs=[.12];                                       # warning puff
    else: hs=np.arange(.1,[0,.7,1.35,1.4][k],.2)
    m.lathe((0,0,0),[(.36,0),(.3,.1),(.18,.1)],rgb('505060'),8)
    for i,h in enumerate(hs):
        r=.13+.1*h+(.05 if k else 0);w=.06*math.sin(h*6+k*2.2)
        m.ellipsoid((w,h+.12,0),(r,.2,r),c[2],nu=8,nv=6,em=c[2]*.4);m.ellipsoid((w,h+.12,-r*.6),(r*.65,.17,r*.6),c[1] if i%2 else c[0],nu=8,nv=6,em=c[1]*.4)
    return m
def hammer(sk):
    c=[rgb('90a8ff'),rgb('b0b0b8'),rgb('9040f0')][sk];m=Mesh();m.box(-.05,.05,.75,1.45,-.05,.05,rgb('808090'));m.lathe((0,.42,-.42),[(0,0),(.36,.0),(.42,.1),(.42,.7),(.36,.84)],c,8,ax=2,rot=math.pi/8)
    for a in range(8): t=a*math.pi/4;m.spike((.36*math.cos(t),.44+.36*math.sin(t),-.1),(.56*math.cos(t),.44+.56*math.sin(t),-.1),.09,rgb('e8f0ff'),4)
    m.lathe((0,.42,-.45),[(.2,0),(0,-.05)],AMB,8,ax=2);return m
def slab(sk):
    m=Mesh();c,e=[(rgb('90a8ff'),WHT),(rgb('d89038'),rgb('ff7010')),(rgb('808090'),rgb('108080'))][sk]
    for k in range(3): m.box(-.78+k*.52,-.28+k*.52,-.28,0,-.55,.55,c,top=e if k!=1 else c*1.1,bev=.05,t=2)
    return m
def portal(k):
    m=Mesh();gear(m,(0,.75,0),.7,.1,2,rgb('10c0c0'),8,rgb('ffffff'));p=np.concatenate(m.p);q=Mesh();c=np.array([0,.75,0]);q.tris((p-c)@rot(2,k*math.pi/8).T+c,None,np.concatenate(m.c),(0,.15,.15));return q
def dust(k):
    m=Mesh()
    for j in(-1,0,1): m.ellipsoid((j*(.2+.13*k),.14+.05*k,0),np.ones(3)*(.19-.045*k),[WHT,rgb('b0b0b8'),WHT][j+1],nu=8,nv=6)
    return m
def orb(sk,k):
    m=Mesh();c=[(WHT,rgb('90a8ff')),(rgb('ffff20'),rgb('ff5000')),(rgb('ff90ff'),rgb('8030f0'))][sk];m.ellipsoid((0,.32,0),(.32,.32,.32),c[0],nu=9,nv=6,R=rot(0,k*.8),colf=lambda d,C:(C.__setitem__(np.sin(d[:,0]*9+d[:,1]*7)>.2,c[1]),C)[1]);return m
def cart(ph=0,lean=0,air=0):
    h=hero(0,idle=0 if air else 1,air=1 if air else 0,lean=.12);R=rot(2,-lean*.22);m=Mesh();up=.12 if air else .02*math.sin(ph)
    for p,n,c,e in zip(h.p,h.n,h.c,h.e):
        k=(p[:,:,1].mean(1)>.42);m.p.append(((p[k]+np.array([0,.06+up,0]))@R.T).astype(np.float32));m.n.append(n[k]);m.c.append(c[k]);m.e.append(e[k])
    b=Mesh();b.box(-.55,.55,.16,.62,-.5,.5,rgb('b87030'),top=rgb('502810'),bev=.03,t=2);b.box(-.6,.6,.58,.7,-.56,-.42,rgb('ffa010'),t=2)
    for q in(-1,1): b.lathe((q*.62,.17,-.3),[(0,-.06),(.17,-.06),(.17,.06),(0,.06)],rgb('606070'),8,ax=0);b.box(q*.33-.06,q*.33+.06,.24,.54,-.53,-.5,rgb('ffa010'),t=2)
    for p,c,e in zip(b.p,b.c,b.e): m.tris((p+np.array([0,up,0],np.float32))@R.T,None,c,None);m.e[-1]=e
    return m
def crop(im,cmax=3):
    w=im.shape[1];mid=w//2;c=np.where(im.any(0))[0];wt=max(mid-c[0],c[-1]-mid+1);cols=min(cmax,1 if wt<=4 else 2 if wt<=8 else 3 if wt<=12 else 4);hh=im.shape[0]-np.where(im.any(1))[0][0];rows=1 if hh<=16 else 2;x0=mid-cols*4
    return cols,rows,im[im.shape[0]-rows*16:,x0:x0+cols*8]
def build2():
    d=build();O=d['O'];SC=[160/z for z in(24,18.5,14.5,11.5,9.4,7.8,6.4,5.4)]
    fn={9:[lambda s=s,k=k:jet(s,k) for s in range(3) for k in range(4)],10:[lambda s=s:hammer(s) for s in range(3)],13:[lambda s=s,k=k:orb(s,k) for s in range(3) for k in range(2)],14:[lambda k=k:portal(k) for k in range(2)]}
    for t,fs in fn.items(): O[t]=(len(fs),[crop(shot(g(),24,32,min(p,24.5) if t!=9 else min(p,23),pitch=.3)) for p in SC for g in fs])
    O[11]=(3,[crop(shot(slab(s),40,16,20.4,base=10,pitch=.26),4) for s in range(3)])
    O[12]=(3,[(2,1,shot(dust(k),16,16,20,base=3)) for k in range(3)])
    bs=[]
    for b in range(3): bs.append([shot(BOSS[b](*a),48,48,p*(.9 if b==0 else .97),pitch=.22,ss=5) for p in(12.6,16.4,20.2) for a in((0,0),(math.pi,0),(1,1),(0,2))])
    ch=[[shot(BOSS[b](k*math.pi/2+.8,m),32,48,14.6,pitch=.25) for k,m in((0,1),(2,1))] for b in(0,2)]
    d['H']+=[shot(cart(0),32,32,19.5),shot(cart(3.14),32,32,19.5),shot(cart(0,-1),32,32,19.5),shot(cart(0,1),32,32,19.5),shot(cart(0,0,1),32,32,19.5)]
    d['B']=bs;d['C']=ch;return d
if __name__=='__main__':
    d=build2();pickle.dump(d,open('gen/spr.pkl','wb'));pal=(SPC*255).astype(np.uint8);pal[0]=(90,130,90)
    cv=np.zeros((48*6,48*12),np.uint8)
    for b in range(3):
        for k,im in enumerate(d['B'][b]): cv[b*48:b*48+48,k*48:k*48+48]=im
    x=0
    for c in d['C']:
        for im in c: cv[144:192,x:x+32]=im;x+=34
    for im in d['H'][-5:]: cv[160:192,x:x+32]=im;x+=34
    x=0;y=192
    for t in(9,10,13,14,11,12):
        n,fr=d['O'][t]
        for c,r,im in (fr[5*n:6*n] if t not in(11,12) else fr):
            if x>540:x=0;y+=34
            cv[y+32-r*16:y+32,x:x+c*8]=im;x+=c*8+4
    Image.fromarray(pal[cv]).resize((cv.shape[1]*3,cv.shape[0]*3),0).save('shots/spr2.png')
