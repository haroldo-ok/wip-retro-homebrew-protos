import numpy as np, pickle
from mesh import *; import worlds, vq, sprites
from quant import *
def beam(m,a,b,w,z0,z1,col,ext=True,**k):
    a,b=np.array(a,float),np.array(b,float); d=b-a; d/=np.linalg.norm(d); n=np.array([-d[1],d[0]])*w/2
    if ext: a=a-d*w/2; b=b+d*w/2
    Q=[a-n,b-n,b+n,a+n]; c=w*.22
    m.quad(*[(*q,z0) for q in [a-n+(n+d*0)*.3,b-n+n*.3,b+n-n*.3,a+n-n*.3]],col,**k)
    k2=dict(k); dk=tuple(x*.75 for x in col)
    for i in range(4):
        p,q=Q[i],Q[(i+1)%4]; m.quad((*p,z0+c),(*q,z0+c),(*q,z1),(*p,z1),dk,**k2)
        ip=[a-n*.7,b-n*.7,b+n*.7,a+n*.7]; m.quad((*ip[i],z0),(*ip[(i+1)%4],z0),(*q,z0+c),(*p,z0+c),tuple(min(1,x*1.15) for x in col),**k2)
G={'D':[((0,0),(0,1)),((0,1),(.45,1)),((.45,1),(.7,.75)),((.7,.75),(.7,.25)),((.7,.25),(.45,0)),((.45,0),(0,0))],
'E':[((0,0),(0,1)),((0,1),(.65,1)),((0,.5),(.5,.5)),((0,0),(.65,0))],'P':[((0,0),(0,1)),((0,1),(.65,1)),((.65,1),(.65,.45)),((.65,.45),(0,.45))],
'V':[((0,1),(.36,0)),((.36,0),(.72,1))],'C':[((.68,1),(0,1)),((0,1),(0,0)),((0,0),(.68,0))],'T':[((0,1),(.72,1)),((.36,1),(.36,0))],
'O':[((0,0),(0,1)),((0,1),(.68,1)),((.68,1),(.68,0)),((.68,0),(0,0))],'R':[((0,0),(0,1)),((0,1),(.65,1)),((.65,1),(.65,.48)),((.65,.48),(0,.48)),((.25,.48),(.68,0))],
'3':[((0,1),(.65,1)),((.65,1),(.65,0)),((.1,.5),(.65,.5)),((0,0),(.65,0))],'-':[((.1,.5),(.5,.5))]}
def text(s,x,y,h,col,z,w=.2,sp=1.0,depth=.35,**k):
    m=Mesh(); tot=len(s)*sp-.3
    for i,c in enumerate(s):
        for a,b in G[c]:
            p=lambda q:((x+(i*sp-tot/2+q[0])*h),y+q[1]*h); beam(m,p(a),p(b),w*h,z,z+depth,col,**k)
    return m.arr()
def scene(eye):
    seg=worlds.w1(); t=[shift(seg,dz=k*4) for k in range(-1,9)]
    t.append(text('DEEP',0,.40,.46,(1,.62,.12),.45,spec=.5,emis=.15)); t.append(text('VECTOR',0,-.26,.46,(.25,.75,1),.35,sp=.98,spec=.5,emis=.15))
    t.append(shift(xform(text('3-D',0,-.12,.3,(1,.18,.2),0,emis=.3),rot(rz=.12)),.98,-.62,.2))
    s=xform(sprites.ship(),rot(rx=-.35)); s[:,:9]*=.62; t.append(shift(s,0,-.62,1.0))
    a,f,d=worlds.ENV[0]
    return worlds.render(np.concatenate(t),256,144,[eye*.09,0,-2+.0,128,eye*128*.09/2.6,128,76],[[0,.5,.2,.4,.42,.5,.05,0],[-.6,1.0,.6,.75,.75,.8,.05,1]],[.1,.11,.16]+f+[.012],4)[...,:3]*1.15
def build():
    # z of scene is relative to camera at -2: shift foreground
    L,R=[(scene(e).clip(0,1)*255) for e in(-1,1)]
    im=np.concatenate([L,R],0); sel=pick(im,strength=44)
    vq.CH=36; vq.NC=36*32; vq.S_=9999
    q=dither(im,sel,44); W=vq.World(sel); r=vq.encode(W,q,None,None,350,350,.02,.02)
    out=vq.draw(W,r); pickle.dump((sel,W.t[:W.n].copy(),r[0],r[1]),open('cache/title.pkl','wb')); return im,out,W.n,r[3]
if __name__=='__main__':
    from PIL import Image
    im,o,n,e=build(); print(n,e); Image.fromarray(np.concatenate([np.concatenate([im[:144],im[144:]],1),np.concatenate([o[:144],o[144:]],1)],0).astype(np.uint8)).save('shots/title.png')
