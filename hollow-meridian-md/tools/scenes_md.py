"""Mega Drive ground: 36-degree repeat = 128 px, 6 m period, 48 phases, much more surface detail than the 8-bit version."""
import numpy as np
from geo import *
from scenes import LV,at,pano,ridge,letters,glyph
import models as M
P=6.0;NPH=48;ST=2*np.pi/10
def ground(l,phase):
    v=LV[l];m=Mesh();off=-phase*P/NPH;R=np.random.RandomState(170+l);N=10
    jit=R.uniform(*((.95,1.04) if l==1 else (.95,1.05) if l in(0,5) else (.91,1.08)),(6,N));mix=R.uniform(0,1,(6,N));ga,gb=np.array(v['ga']),np.array(v['gb'])
    for k in range(0,11):
        for q in range(6):
            r0=k*P+off+q;r1=r0+1
            if r1<2.2 or r0>58: continue
            r0=max(r0,2.0)
            for i in range(-3,N+3):
                a,b=(i-.0)*ST/N,(i+1)*ST/N;j=i%N;base=(ga if q%2==0 else gb);w=.12 if l==1 else .2
                c=(base*(1-w)+(ga*mix[q,j]+gb*(1-mix[q,j]))*w)*jit[q,j]
                m.quad(at(a,r0),at(b,r0),at(b,r1),at(a,r1),tuple(np.clip(c,0,1)))
            if l==5 and q in(0,3):   # glowing circuit seams
                m.quad(at(-.3,r0,.004),at(ST+.3,r0,.004),at(ST+.3,r0+.09,.004),at(-.3,r0+.09,.004),(1,.16,.1),.75)
            if l==4 and q==2: m.quad(at(-.3,r0,.004),at(ST+.3,r0,.004),at(ST+.3,r0+.07,.004),at(-.3,r0+.07,.004),(.3,.6,1),.7)
            m.group()
    if l==5:
        for i in(-1,4,9,14): m.quad(at(i*ST/N,2,.004),at(i*ST/N+.012,2,.004),at(i*ST/N+.012,55,.004),at(i*ST/N,55,.004),(.8,.12,.1),.6)
        m.group()
    if l==0:                     # lava cracks
        for k in range(0,8):
            for s in range(3):
                a0=R.uniform(0,ST) if k==0 else cr[s][0]
                if k==0:
                    if s==0: cr=[]
                    pts=[(a0,R.uniform(0,5))]
                    for _ in range(4): pts.append((pts[-1][0]+R.uniform(-.07,.07),pts[-1][1]+R.uniform(.25,.5)))
                    cr.append((a0,pts))
                for (a,r),(b,q) in zip(cr[s][1],cr[s][1][1:]):
                    r+=k*P+off;q+=k*P+off
                    if r<2.2: continue
                    for j in(-1,0,1): m.quad(at(a+j*ST,r,.006),at(a+j*ST+.022,r+.03,.006),at(b+j*ST+.018,q,.006),at(b+j*ST-.004,q,.006),(1,.5,.12),.9)
            m.group()
    items=[(R.uniform(0,ST),(i+.5)*P/11,R.uniform(.45,.95),R.uniform(0,6),i) for i in range(11)]
    for k in range(0,6):
        for a,r,s,y,i in items:
            rr=k*P+off+r
            if rr<2.3: continue
            t=Mesh();c=[min(1,x*1.25) for x in v['ga']]
            if l in(0,3):
                t.prism(0,0,-.02,.26*s,.34*s,.12*s,6,c,rot=y,dx=.05)
                if i%2: t.prism(.38*s,.1,-.02,.13*s,.17*s,.06*s,5,c,rot=y)
            elif l==1: t.prism(0,0,0,.55*s,.13*s,.01,5,(.75,.95,1),rot=y,dx=.1);t.prism(.2,0,0,.3*s,.1,.01,4,(.6,.85,1),dx=.08);t.prism(-.16,.05,0,.2*s,.07,.01,4,(.85,.9,1),dx=-.05)
            elif l==2:
                if i%3==0: t.box(-.5,.5,-.3,.3,0,.05,(.6,.6,.45));t.box(-.35,.35,-.18,.18,.05,.06,(.08,.08,.08))
                elif i%3==1: t.box(-.22,.22,-.16,.16,0,.2*s,c,t=.7)
                else: t.box(-.6,.6,-.05,.05,0,.05,(1,.75,.1),.7)
            elif l==4:
                if i%2: t.prism(0,0,0,.01,.6*s,.6*s,9,(.35,.6,.95),.8,sy=.6)
                else: t.box(-.25,.25,-.2,.2,0,.22*s,(.4,.42,.6),t=.6)
            else:
                if i%2: t.prism(0,0,0,.02,.36*s,.36*s,6,(1,.25,.12),.9)
                else: t.prism(0,0,0,.4*s,.25,.02,4,(.6,.4,.55),rot=y)
            for j in(-1,0,1): m.add(t,at(a+j*ST,rr),y if l!=2 else a+j*ST)
    return m
