import numpy as np
from mesh import *
from quant import *
LI=[[-3,5,-6,.8,.8,.85,.004,1],[4,2,-5,.35,.38,.5,.004,0]]; EN=[.3,.3,.36,0,0,0,0]
def shot(tr,W,H,px_per_unit,dist=9,ss=5,cy=None,persp=1.0,shx=0):
    f=px_per_unit*dist
    return render(tr,W,H,[0,0,-dist,f,shx,W/2,H/2 if cy is None else cy],LI,EN,ss)
def ship():
    m=Mesh(); Wt=(.86,.88,.95);B=(.2,.35,.95);R=(.95,.15,.12);G=(.42,.45,.55)
    m.lathe([(-.55,.10),(-.5,.17),(0,.2),(.5,.13),(1.0,.02)],Wt,14,scale=(1,.8,1),spec=.6)
    m.ball((0,.13,.12),.11,(.15,.75,1),12,scale=(1,.8,2.2),spec=1,emis=.2)
    for s in(1,-1):
        P=[(s*.12,-.02,.35),(s*1.0,-.14,-.28),(s*1.0,-.14,-.5),(s*.12,-.02,-.45)]
        U=[(a,b+.05,c) for a,b,c in P]; m.quad(*U,Wt,spec=.5); m.quad(*P,B)
        m.quad(P[2],P[3],U[3],U[2],G); m.quad(P[1],P[2],U[2],U[1],R)
        m.quad(*[(s*.62,-.035,.0),(s*.8,-.055,-.13),(s*.8,-.055,-.5),(s*.62,-.035,-.48)],R)
        m.lathe([(-.62,.1),(-.55,.13),(.1,.12),(.3,.03)],G,12,at=(s*.34,-.02,0),spec=.6)
        m.ball((s*.34,-.02,-.6),.095,(1,.75,.2),10,scale=(1,1,.4),emis=1)
        m.tri((s*.3,.08,-.1),(s*.5,.42,-.55),(s*.3,.08,-.55),B); m.tri((s*.33,.08,-.1),(s*.53,.42,-.55),(s*.33,.08,-.55),B)
        m.box((s*1.0-.04,-.2,-.6),(s*1.0+.04,-.06,.1),R)
    return m.arr()
def enemy(w,big=0):
    m=Mesh()
    if w==0:   # red gyro drone
        R=(.95,.15,.3);G=(.75,.75,.8)
        m.ball((0,0,0),.42,R,16,spec=.8); m.ball((0,0,-.34),.2,(1,.95,.4),12,emis=.9)
        for s in(1,-1): m.lathe([(-.16,.1),(0,.3),(.1,.36),(.16,.1)],G,14,axis=0,at=(s*.72,0,0),spec=.7); m.box((min(s*.3,s*.7),-.07,-.07),(max(s*.3,s*.7),.07,.07),G); m.spike((s*.72,.25,0),(s*.95,.6,-.1),.1,R,5); m.spike((s*.72,-.25,0),(s*.95,-.6,-.1),.1,R,5)
    elif w==1: # green spiked mine
        G=(.3,.95,.4)
        m.ball((0,0,0),.46,(.75,.95,.8),14,spec=.8)
        for i in range(8):
            a=i*np.pi/4; m.spike((.3*np.cos(a),.3*np.sin(a),0),(np.cos(a)*.98,np.sin(a)*(.98 if not i%2 else .8),-.1),.17,G,6,spec=.6)
        m.ball((0,0,-.38),.2,(.1,.7,1),10,emis=.8)
    else:      # yellow manta crystal
        Y=(1,.8,.15)
        m.lathe([(-.7,.02),(-.2,.3),(.5,.02)],(1,.95,.6),6,smooth=False,spec=.9)
        for s in(1,-1):
            m.tri((s*.1,.12,-.3),(s*1.0,.32,.1),(s*.15,0,.4),Y,spec=.8,emis=.4); m.tri((s*.1,-.12,-.3),(s*1.0,.32,.1),(s*.15,0,.4),Y,spec=.8,emis=.4); m.tri((s*.1,.12,-.3),(s*1.0,.32,.1),(s*.1,-.12,-.3),(1,.6,.1),spec=.8,emis=.4)
            m.spike((s*.12,-.2,0),(s*.4,-.75,-.1),.12,(1,.45,.1),5,spec=.7,emis=.4)
        m.ball((0,.03,-.55),.13,(1,.2,.2),8,emis=1)
    if big:
        G=(.6,.62,.72); E=[(1,.3,.3),(.4,1,.5),(1,.85,.3)][w]
        m.lathe([(.12,.78),(.0,.98),(.12,1.04),(.3,.98),(.3,.78)],G,24,spec=.7)
        for i in range(8):
            a=(i+.5)*np.pi/4; m.ball((np.cos(a)*.9,np.sin(a)*.9,0),.11,E,8,emis=.7)
        for s in(1,-1):
            m.box((s*1.18-.14,-.55,-.2),(s*1.18+.14,.55,.4),G,spec=.5); m.lathe([(-.7,.1),(-.7,.14),(.0,.14)],E,10,at=(s*1.18,-.38,0),spec=.6); m.lathe([(-.7,.1),(-.7,.14),(.0,.14)],E,10,at=(s*1.18,.38,0),spec=.6)
    return m.arr()
def blast(i):
    m=Mesh(); Y,O,R=(1,1,.75),(1,.75,.15),(1,.28,.08)
    if i==0: m.ball((0,0,0),.5,Y,12,emis=1); [m.ball((np.cos(a)*.4,np.sin(a)*.4,.1),.25,O,10,emis=.8) for a in np.arange(5)*1.257]
    if i==1: m.ball((0,0,-.2),.42,Y,12,emis=1); [m.ball((np.cos(a)*.58,np.sin(a)*.58,.1),.3,O if k%2 else R,10,emis=.75) for k,a in enumerate(np.arange(7)*.898+.3)]
    if i==2: [m.ball((np.cos(a)*(.75 if k%2 else .5),np.sin(a)*(.75 if k%2 else .5),.1),.17,R if k%2 else O,10,emis=.75) for k,a in enumerate(np.arange(10)*.628+.2)]
    return m.arr()
def orb():
    m=Mesh(); m.ball((0,0,0),.5,(.2,.9,1),14,spec=1,emis=.25)
    m.lathe([(-.1,.75),(-.1,.95),(.1,.95),(.1,.75)],(1,1,1),20,spec=.8,emis=.2); return m.arr()
def bolt(c1,c2):
    m=Mesh(); m.ball((0,0,0),.5,c1,12,emis=1); m.ball((0,0,-1),.28,c2,10,emis=1); return m.arr()
def items():
    """name -> list of (img HxWx4)"""
    o={}
    s=ship()
    o['ship']=[shot(xform(s,rot(rx=[-.34,-.17,.06][p+1],rz=-b*.23)),32,16,14.4,cy=8.8) for p in(-1,0,1) for b in(-2,-1,0,1,2)]
    SZ=[(8,16,3.2),(16,16,5.4),(16,16,7.8),(24,16,None),(32,32,15.)]
    for w in range(3):
        e=enemy(w); L=[]
        for fr in(0,1):
            R=rot(rx=.1,rz=fr*np.pi/8) if w==1 else rot(rx=[.35,-.25][fr] if w==0 else [.05,.3][fr],rz=[-.12,.12][fr])
            for i,(a,b,sc) in enumerate(SZ):
                if i==4 and fr: continue
                if sc is None: sc=[10.6,8.2,11.][w]
                L.append(shot(xform(e,R),a,b,sc))
        o[f'en{w}']=L
        o[f'boss{w}']=[shot(xform(enemy(w,1),rot(rx=.12*q,ry=.22*q)),40,32,14.2) for q in(-1,1)]
    o['blast']=[shot(blast(i),16,16,[10,9,9][i]) for i in range(3)]
    o['shot']=[shot(bolt((.3,1,.5),(1,1,1)),8,16,6.4),shot(bolt((.3,1,.5),(1,1,1)),8,16,3.6)]
    o['eshot']=[shot(bolt((1,.35,.1),(1,1,.5)),8,16,7.2),shot(bolt((1,.35,.1),(1,1,.5)),8,16,3.6)]
    r=np.zeros((16,8,4),np.float32)
    for x,y in[(0,4),(1,4),(6,4),(7,4),(3,1),(3,7),(4,1),(4,7)]: r[y+3,x]=(1,1,.3,1)
    o['ret']=[r]
    o['orb']=[shot(orb(),8,16,4),shot(orb(),16,16,8)]
    return o
def quantise(im,sel,strength=26,outline=True):
    a=im[...,3]>.45; c=im[...,:3]/np.maximum(im[...,3:],1e-3); q=dither(c.clip(0,1)*255,sel[1:],strength)+1
    q=np.where(a,q,0)
    if outline:
        k=np.zeros_like(a)
        for d,ax in[(1,0),(-1,0),(1,1),(-1,1)]:
            r=np.roll(a,d,ax); 
            if ax==0: r[0 if d>0 else -1]=0
            else: r[:,0 if d>0 else -1]=0
            k|=r
        blk=sel[1:].index(0)+1; q=np.where(k&~a,blk,q)
    return q.astype(np.uint8)
def tall(q):
    """8x16 sprite order: columns left-right in each 16px row"""
    o=[]
    for y in range(0,q.shape[0],16):
        for x in range(0,q.shape[1],8): o+=[q[y:y+8,x:x+8],q[y+8:y+16,x:x+8]]
    return o
def build():
    it=items(); px=[]
    for k,v in it.items():
        for im in v:
            a=im[...,3]>.45; p=(im[...,:3]/np.maximum(im[...,3:],1e-3))[a].clip(0,1)*255; px.append(np.repeat(p,3 if k=='ship' else 1,0))
    sel=[0]+pick(np.concatenate(px),15,fixed=(0,63,15,3),strength=26)
    return sel,{k:[quantise(im,sel,outline=k not in('ret','shot','eshot','blast')) for im in v] for k,v in it.items()}
if __name__=='__main__':
    from PIL import Image
    sel,it=build(); P=ALL[sel].copy(); P[0]=(60,60,110); print(sel)
    sh=np.zeros((330,330),np.uint8); y=0;
    for k in it:
        x=0; h=max(i.shape[0] for i in it[k])
        for i in it[k]:
            if x+i.shape[1]>330: x=0;y+=h
            sh[y:y+i.shape[0],x:x+i.shape[1]]=i; x+=i.shape[1]+1
        y+=h+1
        if y>300: print('clip',k); break
    Image.fromarray(P[sh].astype(np.uint8)).resize((990,990),0).save('shots/spr.png')
