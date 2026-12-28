# Pre-rendered sprites: articulated 3D models -> ray-baked light -> rasterised -> 15 colours
import numpy as np, math, pickle
from PIL import Image
from mesh import Mesh, render
from levels import rgb, gear
# SMS sprite palette (index 0 transparent); 2 bits/channel
SP=[(0,0,0),(0,0,0),(1,0,2),(1,1,3),(2,2,3),(3,3,3),(3,2,0),(3,1,0),(2,0,0),(3,2,1),(2,1,0),(0,2,2),(1,3,3),(1,1,1),(2,2,2),(3,3,0)]
SPC=np.array(SP)*85/255.
def rot(ax,a):
    c,s=math.cos(a),math.sin(a);return np.array({0:[[1,0,0],[0,c,-s],[0,s,c]],1:[[c,0,s],[0,1,0],[-s,0,c]],2:[[c,-s,0],[s,c,0],[0,0,1]]}[ax])
INDI,LAV,AMB,CREAM,TAN,BLK,WHT=map(rgb,('4438c8','8c84f0','ffa010','f4f0f4','9c9ca4','101018','ffffff'))
class Rig:   # wraps a mesh with a transform stack
    def __init__(s): s.m=Mesh();s.R=np.eye(3);s.t=np.zeros(3)
    def ell(s,c,r,col,R=None,**k): s.m.ellipsoid(s.R@np.asarray(c,float)+s.t,r,col,s.R if R is None else s.R@R,**k)
    def spike(s,a,b,r,col,n=6,em=None): s.m.spike(s.R@np.asarray(a,float)+s.t,s.R@np.asarray(b,float)+s.t,r,col,n,em=em)
def bands(d,C):  # shell: indigo plates with glowing amber bands
    a=np.arctan2(d[:,1],d[:,2]);k=np.floor((a+math.pi)/(math.pi/4.5));f=(a+math.pi)/(math.pi/4.5)-k
    C[:]=np.where(((f>.70)&(np.abs(d[:,0])<.93))[:,None,None],AMB,np.where((k%2==0)[:,None,None],INDI,LAV*.92));return C
def hero(phase=0,air=0,lean=.25,wave=0,idle=0,dead=0):
    # faces +z. ~1.3 tall
    r=Rig();s_=math.sin(phase);c_=math.cos(phase);bob=0 if air or idle else abs(math.cos(phase))*.07
    if idle: s_=c_=0;bob=.02*math.sin(phase)
    r.t=np.array([0,.60+bob,0]);r.R=rot(0,lean)
    r.ell((0,.0,.06),(.30,.36,.27),CREAM)
    r.ell((0,.07,-.06),(.40,.45,.38),INDI,nu=26,nv=18,colf=bands,cut=lambda d:d[:,2]<.35)
    # head
    H=Rig();H.m=r.m;H.R=r.R@rot(0,-lean*1.1+(0 if idle else .06*s_));H.t=r.t+r.R@np.array([0,.46,.16])
    H.ell((0,.06,.02),(.235,.215,.235),TAN*1.15);H.ell((0,-.02,.24),(.12,.105,.2),CREAM);H.ell((0,.02,.43),(.055,.05,.05),BLK)
    H.ell((0,.15,-.07),(.225,.16,.225),INDI,colf=lambda d,C:(C.__setitem__(np.abs(d[:,0])<.22,AMB),C)[1])
    for s in(-1,1):
        H.ell((s*.105,.10,.195),(.07,.085,.055),WHT);H.ell((s*.10,.095,.245),(.035,.05,.022),BLK)
        H.ell((s*.20,.22,-.03),(.085,.11,.045),TAN*1.1,rot(2,-s*.5));H.ell((s*.205,.22,.0),(.05,.07,.035),LAV,rot(2,-s*.5))
    # scarf + tails
    r.ell((0,.33,.10),(.25,.09,.23),rgb('ff3808'))
    fl=.12*math.sin(phase*2+1)
    for k in range(3): r.ell((.14+.05*k,.30+.02*k+fl*k*.5,-.26-.14*k),(.075,.05,.1),rgb('ff4008'))
    # tail
    for k in range(4): r.ell((.04*s_*k,-.22+.03*k,-.32-.11*k),(.09-.017*k,.09-.017*k,.1),TAN)
    # limbs
    for s in(-1,1):
        q=s*s_
        if air: lz,ly,az,ay=(.18*s,.02 if s>0 else -.10,-.05,.32) if air==1 else (.12*s,-.12,-.1,.36)
        elif idle: lz,ly,az,ay=0,0,.10,-.12
        else: lz,ly,az,ay=.30*q,max(0,s*c_)*.2,-.30*q,-.06+.05*abs(q)
        h=np.array([s*.17,.30+bob,0.]);ft=np.array([s*.19,.07+ly,lz+.05])
        for u in(.25,.6): r.m.ellipsoid(h*(1-u)+ft*u,(.095,.12,.1),TAN)
        r.m.ellipsoid(ft+[0,0,.05],(.105,.075,.17),rgb('10a8a8'))
        sh=r.t+r.R@np.array([s*.33,.18,.05]);hn=sh+np.array([s*.14,ay-(.1 if not air else 0),az+.06])
        for u in(.3,.65): r.m.ellipsoid(sh*(1-u)+hn*u,(.07,.09,.07),TAN)
        r.m.ellipsoid(hn,(.09,.09,.09),CREAM)
    return r.m
def ball(a,yaw=0):
    r=Rig();r.t=np.array([0,.48,0]);r.R=rot(0,a);r.ell((0,0,0),(.42,.47,.47),INDI,nu=28,nv=20,colf=bands)
    r.ell((0,.42,.12),(.12,.1,.14),TAN);r.ell((0,.3,-.33),(.3,.1,.1),rgb('ff4008'));return r.m
BR,BR2=rgb('d89038'),rgb('8a5020')
def beetle(ph,f):   # clockwork beetle, f=+1 walking right / -1 left
    r=Rig();r.R=rot(1,f*1.0+math.pi);r.t=np.array([0,.36,0])
    r.ell((0,.05,-.05),(.36,.30,.40),BR,colf=lambda d,C:(C.__setitem__(np.abs(d[:,0])<.1,BR2*.6),C)[1]);r.ell((0,-.02,.33),(.2,.17,.17),BR2)
    for s in(-1,1):
        r.ell((s*.09,.05,.45),(.07,.08,.05),rgb('ff4010'),em=(.6,.1,0));r.spike((s*.08,.1,.4),(s*.18,.34,.52),.035,BR2,4)
        for k in(-1,0,1): z=k*.22+.1*math.sin(ph+k*2+s);r.spike((s*.25,-.05,k*.22),(s*.48,-.34,z),.07,rgb('505060'),4)
    mm=Mesh();gear(mm,(0,0,0),.2,.05,1,rgb('ffe070'),6);R=r.R
    p=np.concatenate(mm.p)@(R@rot(1,ph/2)).T+(R@np.array([0,.36,-.08])+r.t);r.m.tris(p,None,np.concatenate(mm.c));return r.m
def urchin(ph,f):
    r=Rig();r.R=rot(2,-f*ph/6);b=.03*math.sin(ph);r.t=np.array([0,.44,0]);r.ell((0,0,0),(.27,.27,.27),rgb('7070ff'))
    g=(1+5**.5)/2
    for v in[(0,1,g),(0,-1,g),(0,1,-g),(0,-1,-g),(1,g,0),(-1,g,0),(1,-g,0),(-1,-g,0),(g,0,1),(g,0,-1),(-g,0,1),(-g,0,-1)]:
        v=np.array(v)/1.902;r.spike(v*.18,v*(.46+b),.09,rgb('e8f0ff'),5)
    r.R=np.eye(3)
    for s in(-1,1): r.ell((s*.10,.05,-.25),(.075,.085,.05),WHT);r.ell((s*.09+f*.02,.04,-.30),(.035,.045,.02),rgb('c00000'))
    return r.m
def jelly(ph,f):
    r=Rig();y=.62+.03*math.sin(ph);q=1+.08*math.sin(ph);r.t=np.array([0,y,0])
    r.ell((0,0,0),(.38*q,.33/q,.38*q),rgb('20c8c8'),cut=lambda d:d[:,1]>-.25,em=(.05,.25,.25));r.ell((0,-.07,0),(.33*q,.09,.33*q),rgb('b0ffff'))
    for k in range(6):
        a=k*math.pi/3
        for j in range(4): r.ell((.24*math.cos(a)+.05*math.sin(ph+j*1.3+k),-.15-.12*j,.24*math.sin(a)),(.05,.08,.05),rgb('ffe000') if j%2 else rgb('60ffff'),nu=8,nv=6,em=(.2,.2,0))
    for s in(-1,1): r.ell((s*.13,.04,-.33),(.055,.085,.04),BLK)
    return r.m
def urn(gold):
    m=Mesh();a,b,c=(rgb('ffc020'),rgb('fff080'),rgb('ff7010')) if gold else (rgb('c86830'),rgb('ffc880'),rgb('803018'))
    m.lathe((0,0,0),[(.24,0),(.38,.22),(.42,.42),(.40,.5),(.34,.62),(.2,.74),(.2,.80),(.28,.88),(.24,.9),(0,.9)],a,14,cols=[c,a,b,a,a,c,a,b,c])
    for k in range(7): t=k*2*math.pi/7;m.ellipsoid((.38*math.cos(t),.32,.38*math.sin(t)),(.07,.07,.07),c,nu=8,nv=6)
    return m
def lantern(on):
    m=Mesh();st=rgb('8088b0');m.lathe((0,0,0),[(.34,0),(.34,.12),(.12,.2),(.08,.5),(.09,.62),(.3,.68),(.3,.74),(0,.74)],st,8)
    g=rgb('ffd020') if on else rgb('30508c');m.lathe((0,.74,0),[(.2,0),(.27,.18),(.2,.42),(0,.5)],g,8,em=g*(.9 if on else .1))
    for k in range(4): t=k*math.pi/2+.78;m.box(.25*math.cos(t)-.03,.25*math.cos(t)+.03,.7,1.2,.25*math.sin(t)-.03,.25*math.sin(t)+.03,st)
    m.lathe((0,1.18,0),[(.34,0),(.12,.2),(0,.26)],st,8);return m
def beacon(ph):
    m=Mesh();
    for k,(r,h,c) in enumerate([(.34,1.05,'ff5000'),(.24,.85,'ffa000'),(.14,.6,'ffff40')]):
        w=.07*math.sin(ph+k*2);m.lathe((w,.1,-.16*k),[(r*.5,0),(r,h*.28),(r*.6,h*.62),(0,h)],rgb(c),8,em=rgb(c)*.9)
    return m
def ember(a):
    m=Mesh();R=rot(1,a);T=[];top,bot=np.array([0,.36,0]),np.array([0,-.36,0]);q=[np.array([.25,0,0]),np.array([0,0,.25]),np.array([-.25,0,0]),np.array([0,0,-.25])]
    C=[]
    for k in range(4):
        A,B=q[k],q[(k+1)%4]
        for tip,c in((top,'ffe020'),(bot,'ff8010')):
            t=np.array([A,B,tip]);n=np.cross(t[1]-t[0],t[2]-t[0]);t=t if np.dot(n,t.mean(0))>0 else t[[0,2,1]];T.append(t@R.T);C.append(np.repeat(rgb(c)[None],3,0)*(1.15 if k%2 else .85))
    m.tris(np.array(T),None,np.array(C),(.15,.1,0));return m
def shot(m,w,h,ppu,base=1,pitch=0.32,ss=6,outline=True,yc=None,sun=(-.45,.85,-.6)):
    """orthographic-ish render, feet at bottom row; returns index image"""
    p,o=m.bake(sun,(.50,.50,.46),(.98,.96,.98),24,1.2)
    D=9.;R=rot(0,-pitch);q=p@R.T;cam=np.array([0,0,-D]);im=render(np.ascontiguousarray(q,np.float32),o,cam,ppu*D,w/2,h-base,w,h,ss,np.zeros((h,w,3),np.float32))
    a=im[...,3];c=im[...,:3]/np.maximum(a,1e-3)[...,None]
    d=((c[:,:,None]-SPC[None,None,1:])**2*np.array([.9,1.4,.8])).sum(-1);ix=d.argmin(-1)+1;ix[a<.45]=0
    if outline:
        s=ix>0;n=np.zeros_like(s);n[1:]|=s[:-1];n[:-1]|=s[1:];n[:,1:]|=s[:,:-1];n[:,:-1]|=s[:,1:];ix[n&~s]=1
    return ix.astype(np.uint8)
def turned(m,yaw):
    for i in range(len(m.p)): m.p[i]=(m.p[i]@rot(1,yaw).T).astype(np.float32);m.n[i]=(m.n[i]@rot(1,yaw).T).astype(np.float32)
    return m
def build():
    H=[];pp=21.5
    # hero frames: per dir(8): run 0-7, idle 8-9, rise 10, fall 11 ; then ball: dir(4)*6 ; then death 5
    for d in range(8):
        y=d*math.pi/4
        for k in range(8): H.append(shot(turned(hero(k*math.pi/4),y),32,32,pp))
        for k in range(2): H.append(shot(turned(hero(k*math.pi,idle=1,lean=.08),y),32,32,pp))
        H.append(shot(turned(hero(.6,air=1),y),32,32,pp));H.append(shot(turned(hero(2.2,air=2,lean=-.05),y),32,32,pp))
    for d in range(4):
        for k in range(6): H.append(shot(turned(ball(k*math.pi/6*1.5),d*math.pi/4),32,32,pp*1.2))
    for k in range(5): H.append(shot(turned(hero(k,air=2,lean=-.3-k*.35),math.pi+k*1.3),32,32,pp*(1-.13*k),base=1+k*3))
    # objects: scales by distance; kinds 1..7
    # ppu=160/dz.  8 sizes, geometric
    SC=[160/z for z in(24,18.5,14.5,11.5,9.4,7.8,6.4,5.4)];O={}
    fn={1:[lambda:urn(0)],6:[lambda:urn(1)],5:[lambda:lantern(0),lambda:lantern(1)],2:[lambda k=k,f=f:beetle(k*math.pi/2,f) for f in(1,-1) for k in range(4)],3:[lambda k=k,f=f:urchin(k*math.pi/2,f) for f in(1,-1) for k in range(4)],4:[lambda k=k:jelly(k*math.pi/2,1) for k in range(4)],7:[lambda k=k:beacon(k*math.pi/2) for k in range(4)]}
    for t,fs in fn.items():
        fr=[]
        for s,pu in enumerate(SC):
            for g in fs:
                pu2=min(pu,24.5);im=shot(g(),24,32,pu2,pitch=.3);c=np.where(im.any(0))[0];wt=max(12-c[0],c[-1]-11);cols=1 if wt<=4 else 2 if wt<=8 else 3
                hh=32-np.where(im.any(1))[0][0];rows=1 if hh<=16 else 2;x0=12-cols*4;fr.append((cols,rows,im[32-rows*16:,x0:x0+cols*8]))
        O[t]=(len(fs),fr)
    # ember pickups: 3 sizes (8x16,8x16,16x16) * 4 spin
    EM=[]
    for k in range(4):
        a=k*math.pi/8;m=lambda:ember(a)
        EM.append([shot(m(),8,16,9,base=8,outline=False),shot(m(),8,16,15,base=8,outline=False),shot(m(),16,16,20,base=8)])
    yy,xx=np.mgrid[0:16,0:16];sh=np.where((((xx-7.5)/7.6)**2+((yy-4)/3.6)**2<1)&((xx+yy)%2==0),1,0).astype(np.uint8)
    puff=[]
    for k in range(4):
        m=Mesh();rg=np.random.default_rng(3)
        for j in range(9):
            a=j*.7+.2;R_=.12+.16*k;m.ellipsoid((R_*math.cos(a)*1.2,.5+R_*math.sin(a),0),np.ones(3)*max(.05,.2-.04*k)*rg.uniform(.7,1.3),[WHT,rgb('ffd020'),rgb('ff8010')][j%3],nu=8,nv=6)
        puff.append(shot(m,24,32,20,base=6))
    return dict(H=H,O=O,EM=EM,sh=sh,puff=puff)
if __name__=='__main__':
    d=build();pickle.dump(d,open('gen/spr.pkl','wb'))
    cv=np.zeros((32*14,32*12),np.uint8)
    for i,h in enumerate(d['H']): cv[i//12*32:i//12*32+32,i%12*32:i%12*32+32]=h
    y=32*11
    x=0
    for t,(n,fr) in d['O'].items():
        for s in(1,4,7):
            c,r,im=fr[s*n];
            if x+24>384:x=0;y+=32
            cv[y+32-r*16:y+32,x:x+c*8]=im;x+=26
    x=0;y=32*13
    for e in d['EM']:
        for im in e: cv[y:y+16,x:x+im.shape[1]]=im;x+=18
    for p in d['puff']: cv[y:y+32,x:x+24]=p;x+=26
    pal=(SPC*255).astype(np.uint8);pal[0]=(90,130,90);Image.fromarray(pal[cv]).resize((cv.shape[1]*3,cv.shape[0]*3),0).save('shots/spr.png');print(len(d['H']))
