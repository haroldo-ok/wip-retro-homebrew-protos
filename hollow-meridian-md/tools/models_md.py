"""Extra models made for the Mega Drive version: two bosses, a richer explosion, missile, the player's hull."""
import numpy as np
from geo import Mesh
from models import *
def warden():            # boss 1: four-legged siege fortress
    m=Mesh()
    for sx in(-1,1):
        for sy in(-1,1):
            m.tube((sx*1.0,sy*.9,2.3),(sx*2.55,sy*1.7,2.9),.36,.28,6,MID)
            m.tube((sx*2.55,sy*1.7,2.95),(sx*2.9,sy*2.0,.25),.32,.16,6,DRK)
            m.prism(sx*2.9,sy*2.0,0,.35,.55,.3,6,LGT);m.box(sx*2.55-.22,sx*2.55+.22,sy*1.7-.22,sy*1.7+.22,2.75,3.2,ORG)
    m.prism(0,0,1.6,2.2,.9,1.75,8,DRK,rot=np.pi/8);m.prism(0,0,2.2,3.0,1.75,1.6,8,RED,rot=np.pi/8)
    m.prism(0,0,3.0,3.3,1.45,1.35,8,LGT,rot=np.pi/8);m.prism(0,-.1,3.3,4.1,1.15,.7,6,RED);m.prism(0,-.1,4.1,4.45,.5,.3,6,MID)
    for s in(-1,1):
        m.box(s*1.75-.35,s*1.75+.35,-.7,.8,2.9,3.6,MID,t=.8);m.tube((s*1.75,.7,3.25),(s*1.75,2.5,3.15),.24,.2,7,DRK);m.tube((s*1.75,2.4,3.15),(s*1.75,2.56,3.15),.15,.15,6,YEL,1.0)
        m.box(s*.45-.2,s*.45+.2,.62,.85,3.5,3.75,YEL,1.0)
    m.tube((0,1.4,2.6),(0,1.72,2.6),.42,.36,8,DRK);m.tube((0,1.6,2.6),(0,1.76,2.6),.26,.26,8,CYA,1.0)
    m.tube((-.5,-.6,4.2),(-.6,-.7,5.2),.05,.03,4,WHT);m.box(-.68,-.5,-.8,-.6,5.1,5.3,RED,1.0)
    return m
def oculus():            # boss 2: the Axis guardian, a floating ringed eye
    m=Mesh();c=(0,0,2.7)
    m.ball(c,1.25,10,7,DRK,colf=lambda i,j:LGT if (i+j)%3==0 else MID if (i+j)%3==1 else (.45,.1,.12))
    m.tube((0,.95,2.7),(0,1.42,2.7),.85,.7,10,DRK);m.tube((0,1.3,2.7),(0,1.5,2.7),.52,.5,10,RED,1.0);m.tube((0,1.4,2.7),(0,1.56,2.7),.24,.2,8,YEL,1.0)
    m.torus(c,2.25,.2,(.25,.18,1),18,5,LGT);m.torus(c,2.7,.12,(-.3,.1,1),20,4,RED)
    for i in range(6):
        a=i*np.pi/3+.3;p=(np.cos(a)*2.25,np.sin(a)*2.25);m.prism(p[0],p[1],2.3,2.95,.32,.2,5,ORG);m.prism(p[0],p[1],1.7,2.3,.02,.3,5,YEL,1.0)
    for s,z in((1,3.9),(-1,1.5)): m.prism(0,0,z if s>0 else .35,5.2 if s>0 else z,.5 if s>0 else .04,.03 if s>0 else .5,6,TEA)
    return m
_r2=np.random.RandomState(11)
_B=[(_r2.normal(size=3),_r2.uniform(.35,.75),_r2.uniform(0,.35)) for _ in range(9)];_S=[(_r2.normal(size=3),_r2.uniform(.1,.3),_r2.randint(0,5)) for _ in range(34)]
def boom2(f,n=12):       # layered fireballs cooling from white to red, then smoke, with tumbling plates
    m=Mesh();t=f/(n-1)
    H=[(1,1,1),(1,1,.55),(1,.95,.3),(1,.7,.15),(1,.5,.1),(.95,.25,.1),(.5,.06,.05)]
    if f<2: m.ball((0,0,.95),[.75,1.25][f],9,6,H[f],1.0)
    for d,r,dl in _B:
        d=d/np.linalg.norm(d);u=t-dl*.5
        if u<0: continue
        R=r*(1.2*np.sin(min(1,u*2.2+.45)*np.pi/2))*(1-max(0,u-.45)*1.5)
        if R<=.06: continue
        p=np.array([0,0,.95])+d*np.array([1.15,1,.75])*(.25+u*1.0);p[2]=max(.2,p[2]+u*.7);k=u*8.2
        if k<6.0:
            m.ball(p,R,9,6,H[min(6,int(k)+1)],1.0)
            m.ball(p+np.array([-.12*R,-.62*R,.16*R]),R*.66,8,5,H[min(6,int(k))],1.0)
            if k>1: m.ball(p+np.array([-.2*R,-1.05*R,.26*R]),R*.33,7,4,H[int(k)-1],1.0)
        else: m.ball(p,R,7,5,(.33,.31,.36) if k<7.2 else (.2,.19,.24))
    for i in range(9):
        if f<5: a=i*2*np.pi/9+.3;q=.8+f*.42;m.tube((np.cos(a)*q*.55,0,.9+np.sin(a)*q*.5),(np.cos(a)*q*1.15,0,.9+np.sin(a)*q),.13*(1-t),.01,3,H[min(5,f+1)],1.0)
    for d,s,k in _S:
        d=d/np.linalg.norm(d);p=np.array([0,0,.8])+d*(.3+1.75*t)*np.array([1,1,.95]);p[2]=max(.08,p[2]+.9*t-1.5*t*t);s=s*(1.1-t*.75)
        q=np.roll(d,1)*s;w=np.cross(d,q);m.fan([p+q,p+w,p-q*.8],[RED,ORG,MID,LGT,YEL][k],[0,1,0,0,1][k])
    return m
def missile():
    m=Mesh();m.tube((0,-.5,.8),(0,.35,.8),.13,.13,6,WHT);m.tube((0,.35,.8),(0,.75,.8),.13,.01,6,RED)
    for a in range(4):
        x,z=np.cos(a*np.pi/2+.78),np.sin(a*np.pi/2+.78);m.tri((x*.1,-.5,.8+z*.1),(x*.4,-.6,.8+z*.4),(x*.1,-.05,.8+z*.1),ORG)
    m.tube((0,-.52,.8),(0,-1.25,.8),.16,.01,6,YEL,1.0);return m
def gun(rec,fl):         # the player's own barrel seen from the driver's seat
    m=Mesh();y=-rec
    m.box(-.34,.34,.4,1.7,-.95,-.62,(.62,.62,.68),t=.8);m.box(-.2,.2,.6,1.75,-.66,-.52,(.42,.42,.48),t=.8)
    for s in(-1,1): m.tube((s*.13,.9+y,-.56),(s*.105,2.9+y,-.60),.085,.07,8,(.75,.75,.8));m.tube((s*.105,2.75+y,-.6),(s*.105,3.0+y,-.6),.1,.1,8,(1,.55,.12))
    if fl: 
        for s in(-1,1): m.ball((s*.105,3.1,-.58),.22*fl,7,5,(1,1,.6),1.0);m.ball((s*.105,3.2,-.5),.12*fl,6,4,(1,1,1),1.0)
    return m
