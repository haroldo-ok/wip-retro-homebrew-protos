"""All original 3D polygon models for Hollow Meridian."""
import numpy as np
from geo import Mesh
RED=(.95,.22,.10);ORG=(1,.55,.12);YEL=(1,.95,.3);WHT=(1,1,1);LGT=(.78,.78,.80);MID=(.5,.5,.53);DRK=(.26,.26,.3)
TEA=(.05,.62,.62);CYA=(.3,1,.95);BLK=(.06,.06,.08)
def scarab():            # low armoured crawler, split carapace, twin prongs
    m=Mesh()
    for s in(-1,1):
        m.loft([[(s*.95,-1.1,.12),(s*1.35,-1.0,.12),(s*1.42,.75,.12),(s*1.0,1.0,.12)],[(s*.9,-1.0,.62),(s*1.2,-.9,.55),(s*1.25,.6,.5),(s*.95,.8,.55)]],DRK)
        m.loft([[(s*.05,-1.15,.45),(s*1.0,-.95,.45),(s*1.05,.45,.45),(s*.05,.85,.45)],[(s*.05,-.8,1.12),(s*.6,-.6,1.0),(s*.6,.1,.95),(s*.05,.35,1.05)]],RED)
        m.tube((s*.42,.45,.62),(s*.34,1.42,.58),.15,.07,5,LGT)
        m.box(s*.42-.18,s*.42+.18,-1.2,-1.08,.5,.72,YEL,1.0)
    m.prism(0,-.2,.95,1.38,.36,.2,6,ORG);m.box(-.16,.16,.0,.16,1.08,1.26,YEL,1.0)
    return m
def lancer():            # fast dart with three fins
    m=Mesh()
    m.loft([[(0,1.45,.62)]*4,[(-.42,0,.5),(0,0,.28),(.42,0,.5),(0,0,.95)],[(-.5,-.9,.5),(0,-.9,.3),(.5,-.9,.5),(0,-.9,1.1)]],TEA)
    for s in(-1,1): m.loft([[(s*.3,.25,.5),(s*.3,-.95,.5),(s*.3,-.95,.62)],[(s*1.35,-1.05,.22),(s*1.35,-1.25,.22),(s*1.35,-1.25,.3)]],LGT)
    m.loft([[(-.06,-.1,.9),(.06,-.1,.9),(.06,-1,1.0),(-.06,-1,1.0)],[(-.03,-.95,1.7),(.03,-.95,1.7),(.03,-1.3,1.7),(-.03,-1.3,1.7)]],LGT)
    m.box(-.26,.26,-.98,-.9,.45,.8,CYA,1.0);m.loft([[(-.13,.5,.78),(.13,.5,.78),(.2,.05,.86),(-.2,.05,.86)],[(-.05,.4,.88),(.05,.4,.88),(.09,.1,1.0),(-.09,.1,1.0)]],WHT)
    return m
def bastion():           # heavy walking-fortress look: stacked hex drum + shoulder cannon
    m=Mesh()
    m.prism(0,0,.12,.5,1.42,1.3,6,DRK);m.prism(0,0,.5,.98,1.12,.95,6,MID)
    m.prism(0,0,.98,1.12,1.02,1.02,6,RED);m.prism(0,-.05,1.12,1.62,.78,.5,6,LGT)
    m.tube((0,.4,1.35),(0,1.45,1.28),.2,.17,6,DRK);m.tube((0,1.4,1.28),(0,1.47,1.28),.12,.12,6,YEL,1.0)
    for s in(-1,1):
        m.box(s*.95-.2,s*.95+.2,-.5,.5,.85,1.5,MID,t=.7);m.box(s*.95-.13,s*.95+.13,.44,.53,1.0,1.2,ORG,1.0)
    m.tube((-.3,-.4,1.6),(-.3,-.4,1.98),.05,.03,4,WHT)
    return m
def moth():              # suicide drone: bipyramid with swept wings
    m=Mesh();c=(0,0,.95)
    m.loft([[(0,.95,.95)]*4,[(-.3,0,.95),(0,0,.62),(.3,0,.95),(0,0,1.28)],[(0,-.8,1.0)]*4],ORG)
    for s in(-1,1):
        m.loft([[(s*.2,.35,.95),(s*.2,-.5,.95),(s*.2,-.4,1.05)],[(s*1.4,-.35,1.5),(s*1.3,-.95,1.45),(s*1.35,-.8,1.53)]],YEL)
        m.loft([[(s*.18,-.1,.85),(s*.18,-.55,.85),(s*.18,-.5,.93)],[(s*.95,-.75,.42),(s*.8,-1.1,.42),(s*.85,-1.0,.47)]],RED)
        m.box(s*.12-.07,s*.12+.07,.5,.6,1.0,1.12,WHT,1.0)
    return m
def courier():           # friendly supply satellite
    m=Mesh();m.torus((0,0,1.05),.72,.13,(.25,.35,1),10,5,LGT)
    m.prism(0,0,.75,1.35,.34,.34,6,TEA);m.prism(0,0,1.35,1.7,.34,.02,6,CYA,.9);m.prism(0,0,.4,.75,.02,.34,6,CYA,.9)
    for s in(-1,1): m.box(s*1.1-.32,s*1.1+.32,-.05,.05,.8,1.3,TEA);m.box(s*1.1-.22,s*1.1+.22,-.07,.07,.92,1.18,WHT,.9)
    return m
_r=np.random.RandomState(5);_D=[(_r.normal(size=3),_r.uniform(.12,.3),_r.randint(0,4)) for _ in range(26)]
def boom(f):             # explosion frame 0..7: core + tumbling shards
    m=Mesh();t=f/7
    if f<5:
        r=[.55,.95,1.05,.8,.45][f];m.ball((0,0,.85),r,7,4,[WHT,YEL,YEL,ORG,RED][f],1.0,.8)
        for i in range(7):
            a=i*2*np.pi/7+f*.2;R=r*1.4;m.tube((np.cos(a)*r*.6,0,.85+np.sin(a)*r*.5),(np.cos(a)*R,0,.85+np.sin(a)*R*.7),.18*(1-t),.01,3,[YEL,ORG,ORG,RED,RED][f],1.0)
    for d,s,k in _D:
        d=d/np.linalg.norm(d);p=np.array([0,0,.8])+d*(.4+1.15*t)*np.array([1,1,.75]);p[2]=max(.1,p[2]-.55*t*t);s=s*(1.15-t*.8)
        q=np.roll(d,1)*s;w=np.cross(d,q);m.fan([p+q,p+w,p-q*.8],[RED,ORG,MID,DRK][k],[0,1,0,0][k])
    return m
# ---- obstacles: (A,B) per sector; use neutral ramp materials O=(light) so palette ramp maps on
def shard():
    m=Mesh()
    for x,y,r,h,dx,dy in[(0,0,.42,2.65,.15,.05),(-.45,.1,.28,1.6,-.25,0),(.45,-.15,.27,1.25,.2,-.1),(.1,-.4,.2,.8,.05,-.2)]:
        m.prism(x,y,0,h*.7,r*.8,r,5,(.9,.9,.9),dx=dx*.7,dy=dy*.7,rot=x);m.prism(x+dx*.7,y+dy*.7,h*.7,h,r,.01,5,(1,1,1),dx=dx*.3,dy=dy*.3,rot=x)
    return m
def boulder():
    m=Mesh();r=np.random.RandomState(3);n=8
    R=[[(np.cos(a)*q*r.uniform(.85,1.12),np.sin(a)*q*r.uniform(.85,1.1),z*r.uniform(.93,1.07)) for a in np.arange(n)*2*np.pi/n+z] for z,q in[(0,.85),(.55,.95),(1.15,.72),(1.6,.3)]]
    m.loft(R,(.85,.85,.85));return m
def pylon():             # sensor mast with tilted dish
    m=Mesh();m.prism(0,0,0,.4,.7,.5,6,(.6,.6,.6));m.prism(0,0,.4,1.7,.24,.15,5,(.95,.95,.95),rot=.5)
    m.tube((0,-.05,1.75),(.22,-.5,2.05),.12,.72,8,(.85,.85,.85));m.tube((.2,-.45,2.02),(.42,-.95,2.3),.05,.05,4,(.6,.6,.6));m.prism(.42,-.97,2.25,2.42,.1,.1,5,YEL,1.0);return m
def tank():
    m=Mesh();m.prism(0,0,.25,1.75,.75,.75,9,(.9,.9,.9));m.prism(0,0,1.75,2.15,.75,.25,9,(1,1,1));m.prism(0,0,.8,.98,.79,.79,9,ORG,.8)
    for a in(.5,2.1,3.6,5.2): m.box(np.cos(a)*.7-.09,np.cos(a)*.7+.09,np.sin(a)*.7-.09,np.sin(a)*.7+.09,0,1.0,(.5,.5,.5))
    m.tube((.1,0,2),(.1,0,2.7),.09,.09,5,(.6,.6,.6));return m
def stack():
    m=Mesh();m.box(-.75,.75,-.5,.5,0,.6,(.65,.65,.65));m.prism(-.3,0,.6,2.75,.34,.22,7,(.95,.95,.95));m.prism(.4,0,.6,2.0,.26,.2,7,(.8,.8,.8));m.prism(-.3,0,2.3,2.45,.3,.29,7,RED,.9);return m
def mesa():
    m=Mesh();n=7;f=lambda r,z,s:[(np.cos(a+s)*r*(1+.12*np.sin(3*a)),np.sin(a+s)*r,z) for a in np.arange(n)*2*np.pi/n]
    m.loft([f(.95,0,0),f(.55,.9,.1),f(.5,1.5,.15),f(.88,1.75,.2),f(.8,2.3,.25),f(.35,2.5,.3)],(.95,.95,.95));return m
def arch():
    m=Mesh();m.torus((0,0,.7),.62,.24,(0.25,1,0),9,5,(.9,.9,.9),a0=0,a1=np.pi);
    # feet
    for s in(-1,1): m.prism(s*.62,-s*.15,0,1.0,.36,.24,5,(.85,.85,.85))
    m.torus((0,0,1.25),.6,.24,(0.25,1,0),9,5,(.95,.95,.95));return m
def ruin():
    m=Mesh();m.box(-.8,.8,-.55,.55,0,1.25,(.8,.8,.8));m.box(-.8,.1,-.55,.55,1.25,2.3,(.9,.9,.9));m.loft([[(-.8,-.55,2.3),(.1,-.55,2.3),(.1,.55,2.3),(-.8,.55,2.3)],[(-.8,-.55,2.75),(-.5,-.55,2.35),(-.5,.55,2.35),(-.8,.55,2.65)]],(.9,.9,.9))
    for x in(-.6,-.25,.1,.45):
        for z in(.3,.8,1.5,1.95):
            if z>1.2 and x>-.2: continue
            m.box(x-.09,x+.11,-.57,-.55,z,z+.25,YEL if (x*7+z*3)%2<1 else BLK,.9)
    return m
def buoy():
    m=Mesh();m.prism(0,0,0,.5,.8,.7,8,(.6,.6,.6));m.prism(0,0,.5,1.7,.42,.2,4,(.95,.95,.95),rot=.4);m.prism(0,0,1.7,2.15,.26,.26,6,ORG,1.0);m.prism(0,0,2.15,2.5,.3,.02,6,(.7,.7,.7));return m
def gate():
    m=Mesh()
    for s in(-1,1): m.loft([[(s*.45,-.3,0),(s*.92,-.3,0),(s*.92,.3,0),(s*.45,.3,0)],[(s*.62,-.2,1.5),(s*.92,-.2,1.5),(s*.92,.2,1.5),(s*.62,.2,1.5)],[(s*.1,-.12,2.5),(s*.3,-.12,2.75),(s*.3,.12,2.75),(s*.1,.12,2.5)]],(.9,.9,.9))
    m.ball((0,0,1.35),.33,6,4,RED,1.0);return m
def spire():
    m=Mesh();n=4
    m.loft([[(np.cos(a+k*.45)*r,np.sin(a+k*.45)*r,z) for a in np.arange(n)*2*np.pi/n] for k,(r,z) in enumerate([(.8,0),(.55,.6),(.62,1.1),(.4,1.7),(.42,2.1),(.02,2.8)])],(.95,.95,.95));return m
OBST=[(boulder,pylon),(shard,spire),(tank,stack),(mesa,arch),(ruin,buoy),(gate,spire)]
