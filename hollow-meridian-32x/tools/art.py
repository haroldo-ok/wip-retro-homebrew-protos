"""Renders and converts every asset of the 32X version (256 colours)."""
import sys,os,time,struct,pickle,wave;H_=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,H_);os.chdir(os.path.join(H_,'..'))
import numpy as np
from geo import *;import models32 as M;import scenes as S
from PIL import Image
from scipy.spatial import cKDTree
T0=time.time();log=lambda *a:print('%5.0fs'%(time.time()-T0),*a,flush=True)
FO=1280/(2*np.pi);os.makedirs('.cache',exist_ok=True);os.makedirs('shots',exist_ok=True)
def cached(name,fn):
    f='.cache/'+name+'.pkl'
    if os.path.exists(f) and not os.environ.get('FRESH'): return pickle.load(open(f,'rb'))
    r=fn();pickle.dump(r,open(f,'wb'));log('rendered',name);return r
def save(a,n,z=1): Image.fromarray((np.clip(a,0,1)*255).astype(np.uint8)).resize((a.shape[1]*z,a.shape[0]*z),0).save('shots/'+n)
YC=np.array([[.36,.56,.2],[.95,-.75,-.2],[-.25,-.55,.8]])*np.array([[1.5],[.95],[.75]]);TO=lambda c:(np.asarray(c)@YC.T).astype(np.float32)
B8=np.array([[0,32,8,40,2,34,10,42],[48,16,56,24,50,18,58,26],[12,44,4,36,14,46,6,38],[60,28,52,20,62,30,54,22],[3,35,11,43,1,33,9,41],[51,19,59,27,49,17,57,25],[15,47,7,39,13,45,5,37],[63,31,55,23,61,29,53,21]])/64.-.492
c555=lambda c:np.round(np.clip(c,0,1)*31)/31
def kmeans(px,w,n,fixed=np.zeros((0,3)),it=14,seed=1):
    k,inv=np.unique((np.clip(px,0,1)*31.99).astype(int)@np.array([1024,32,1]),return_inverse=True);W=np.bincount(inv.ravel(),np.broadcast_to(w,len(px)).ravel())**.6
    C=(np.stack([k>>10,k>>5&31,k&31],1))/31.;X=TO(C);R=np.random.RandomState(seed);F=TO(fixed) if len(fixed) else np.zeros((0,3),np.float32)
    d=((X[:,None]-F[None])**2).sum(2).min(1) if len(F) else np.full(len(X),1.);P=[]
    for _ in range(n):
        i=int(np.argmax(d*W*R.uniform(.6,1,len(W))));P.append(C[i]);d=np.minimum(d,((X-X[i])**2).sum(1))
    P=np.array(P)
    for _ in range(it):
        A=np.concatenate([TO(P),F]);lab=np.concatenate([((x[:,None]-A[None])**2).sum(2).argmin(1) for x in np.array_split(X,max(1,len(X)//4000))])
        for j in range(n):
            m=lab==j
            if m.any(): P[j]=(C[m]*W[m,None]).sum(0)/W[m].sum()
            else: e=((X-A[lab])**2).sum(1)*W;P[j]=C[int(e.argmax())]
    return c555(P)
class Pal:
    "256 colours; entry 0 is never drawn with"
    def __init__(s,P): 
        s.P=np.array(P);g=(np.arange(64)+.5)/64;G=np.stack(np.meshgrid(g,g,g,indexing='ij'),-1).reshape(-1,3);t=cKDTree(TO(s.P[1:]));s.L=(t.query(TO(G))[1]+1).astype(np.uint8)
    def q(s,im,amp=.035):
        h,w=im.shape[:2];x=im+np.tile(B8,(h//8+1,w//8+1))[:h,:w,None]*amp if amp else im
        i=np.clip(x*64,0,63).astype(int);return s.L[(i[...,0]<<12)|(i[...,1]<<6)|i[...,2]]
    def near(s,c): return s.q(np.array(c,float).reshape(-1,1,3),0).ravel()
    def raw(s): v=np.round(s.P*31).astype(int);return (v[:,2]<<10|v[:,1]<<5|v[:,0]).astype('>u2').tobytes()
# ================================================================== blobs and generated source
BL={};C=[];H=['#pragma once','#include "types.h"']
def blob(n,b):
    BL[n]=bytes(b);H.append(f'extern const u8 {n}[{len(b)}];')
def arr(ty,name,v,per=24):
    v=[int(x) for x in np.asarray(v).ravel()];C.append(f"const {ty} {name}[{len(v)}]={{\n"+"\n".join(",".join(map(str,v[i:i+per]))+"," for i in range(0,len(v),per))+"};");H.append(f"extern const {ty} {name}[{len(v)}];")
# ================================================================== fixed colours 1..79
FIX=[(0,0,0),(1,1,1),(.86,.88,.92),(.66,.69,.76)]                                       # 1 black 2 white 3 light 4 grey
FIX+=[(.02+.052*i*.92,.025+.052*i*.95,.045+.052*i*1.08) for i in range(1,17)]           # 5..20 metal ramp
FIX+=[(.0,.10,.12),(.0,.22,.24),(.0,.38,.38),(.05,.58,.56),(.15,.8,.76),(.5,1,.96)]      # 21..26 teal
FIX+=[(.35,.14,.02),(.62,.28,.04),(.88,.46,.08),(1,.66,.14),(1,.84,.32),(1,.97,.66)]    # 27..32 amber
FIX+=[(.22,.0,.02),(.45,.02,.04),(.72,.06,.05),(1,.2,.1)]                               # 33..36 red
FIX+=[(.05,.3,.08),(.15,.6,.2),(.45,1,.4)]                                              # 37..39 green
def boom_frames():
    r=[]
    for f in range(12):
        m=M.boom2(f,12);o=render(m,persp(96,96,96*7/4.3,48,48+96*1.15*0/4,0,4)+np.array([0,0,0.]),(0,-7,1.15),16,sun=(-.45,-.62,.7),suncol=(1,.98,.95),amb=(.4,.4,.46),shadow=0);r.append(o)
    return r
BO=cached('boom',boom_frames)
def gun_frames():
    r=[]
    for rc,fl in((0,0),(.55,1.0),(.25,.55)): r.append(render(M.gun(rc,fl),persp(112,56,204,56,-10,0,4),(0,0,0),16,sun=(-.45,-.4,.8),amb=(.35,.35,.4)))
    return r
GU=cached('gun',gun_frames)
un=lambda o:o[...,:3]/np.maximum(o[...,3:],1e-3)
_p=np.concatenate([un(o)[o[...,3]>.5] for o in BO]+[un(o)[o[...,3]>.5] for o in GU])
FIX=c555(np.array(FIX));_n=79-len(FIX);FIX=np.concatenate([FIX,kmeans(_p,1.,_n,FIX)]);NF=1+len(FIX);assert NF==80
FP=Pal(np.concatenate([[(0,0,0)],FIX]))
def spr(o,amp=.03,th=.45): q=FP.q(un(o),amp);q[o[...,3]<th]=0;return q
boomq=[spr(o) for o in BO];blob('boom_px',np.array(boomq).tobytes());gunq=[spr(o) for o in GU];blob('gun_px',np.array(gunq).tobytes())
_s=np.concatenate([np.concatenate(boomq[:6],1),np.concatenate(boomq[6:],1)]);save(np.where(_s[...,None]>0,FP.P[_s],.3),'boom.png');save(np.where(np.concatenate(gunq,1)[...,None]>0,FP.P[np.concatenate(gunq,1)],.3),'gun.png',2)
# ================================================================== models
MATS=[];MIX={}
def mat(c,em,tint):
    k=(tuple(np.round(c,3)),em,tint)
    if k not in MIX: MIX[k]=len(MATS);MATS.append(k)
    return MIX[k]
MODELS=[('SCARAB',M.scarab,()),('LANCER',M.lancer,()),('BASTION',M.bastion,()),('MOTH',M.moth,()),('COURIER',M.courier,()),('WARDEN',M.warden,()),('OCULUS',M.oculus,()),('TEMPEST',M.tempest,()),('TALON',M.talon,()),('MISSILE',M.missile,()),('BOLT',M.shotp,())]
OB=[]
for l,(a,b) in enumerate(M.OBST): MODELS+=[(f'OB{l}A',a,('t',)),(f'OB{l}B',b,('t',))]
for l,s in enumerate((M.stone,M.ice,M.crate,M.stone,M.slab,M.thorn)): MODELS.append((f'SC{l}',s,('t',)))
def bake_all(): return {n:M.bake(M.poly(f)) for n,f,_ in MODELS}
BK=cached('bake',bake_all);mb=bytearray();moff=[];info=[]
from scipy.spatial import ConvexHull
for n,f,t in MODELS:
    V,F,O=BK[n]
    if n[:2]=='SC': V=(V*(1.0)).astype(int)
    while len(mb)%4: mb+=b'\0'
    moff.append(len(mb));h=V[ConvexHull(V[:,:2]).vertices][:,:2]
    while len(h)>10:           # simplify the shadow outline
        i=min(range(len(h)),key=lambda i:abs((h[i]-h[i-1])[0]*(h[(i+1)%len(h)]-h[i-1])[1]-(h[i]-h[i-1])[1]*(h[(i+1)%len(h)]-h[i-1])[0]));h=np.delete(h,i,0)
    nv,nf=len(V),len(F);hdr=20;ov=hdr;oh=ov+nv*6;of=oh+len(h)*4;of+=(-of)%4;FS=14;oo=of+nf*FS;oo+=oo&1;ot=oo;lst=bytearray();tab=[]
    for o in O: tab.append(len(lst)//2);lst+=struct.pack('>%dH'%(len(o)+1),len(o),*o)
    b=struct.pack('>HHHHHHHHHH',nv,nf,len(h),ov,oh,of,oo,oo+64,int(np.sqrt((V**2).sum(1).max())),int(V[:,2].max()))+V.astype('>i2').tobytes()+h.astype('>i2').tobytes();b+=b'\0'*(of-len(b))
    for v,(c,em),nn,two in F:
        neutral=t and em==0 and max(c)-min(c)<.01
        b+=struct.pack('>BBbbbb',len(v)|(128 if two else 0),mat(c,em,bool(neutral)),*[int(round(x*127)) for x in nn],1 if em else 0)+bytes(v if False else [0]*0)
        w=list(v)+[0]*(8-len(v))
        assert len(v)<=8 
        b+=struct.pack('>8H',*w) if nv>255 else bytes(w)
    b2=bytearray(b)
    # wide (16-bit) vertex numbers only for the big machines: record the face size
    fs=22 if nv>255 else 14;oo=of+nf*fs;oo+=oo&1;b2+=b'\0'*(oo-len(b2));struct.pack_into('>HH',b2,12,oo,oo+64)
    b2+=struct.pack('>32H',*tab)+lst;mb+=b2;info.append((n,nv,nf,max(map(len,O))))
    H.append(f'#define M_{n} {len(moff)-1}')
print(info,'materials',len(MATS));blob('model_data',mb);arr('u32','model_off',moff);H.append(f'#define NMAT {len(MATS)}')
# ================================================================== arenas
def bell(x): return x
def pn(seed,lo,hi,n=256,w=None):          # periodic noise, wavelengths lo..hi pixels
    w=w or n;R=np.random.RandomState(seed);X=np.fft.fft2(R.normal(size=(n,w)));f=np.hypot(np.fft.fftfreq(n)[:,None],np.fft.fftfreq(w)[None]);f[0,0]=1;m=((f<1/lo)&(f>1/hi))/f**1.0;m[0,0]=0;x=np.fft.ifft2(X*m).real;return x/np.abs(x).std()/2.2
def vor(n,seed,N=256):
    R=np.random.RandomState(seed);p=R.uniform(0,N,(n,2));t=cKDTree(p,boxsize=N);yy,xx=np.mgrid[0:N,0:N]+.0;d,i=t.query(np.stack([yy.ravel(),xx.ravel()],1),k=3);d=d.reshape(N,N,3);i=i.reshape(N,N,3);return d[...,1]-d[...,0],i[...,0],p,i[...,1],d[...,0]
mix=lambda a,b,t:np.asarray(a)*(1-t[...,None])+np.asarray(b)*t[...,None]
sm=lambda x,a,b:np.clip((x-a)/(b-a),0,1)
def gtex(l):
    v=S.LV[l];ga,gb=np.array(v['ga']),np.array(v['gb']);yy,xx=np.mgrid[0:256,0:256];lum=np.array(v['sc'])*.62+np.array(v['am'])*1.0;R=np.random.RandomState(l+5)
    if l==0:
        e,i,p,j,_=vor(70,3);r=R.uniform(0,1,70);t=mix(gb,ga,r[i]);t=t*(1+.16*pn(1,3,14)+.12*pn(2,14,70))[...,None];gx=np.roll(e,-1,0)-np.roll(e,1,0)+np.roll(e,-1,1)-np.roll(e,1,1)
        t=t*(1+.16*np.clip(gx,-2,2)*(e<5))[...,None];t=t*(.35+.65*sm(e,.6,2.6))[...,None];h=(pn(9,24,120)>.35);k=np.where(h,1-sm(e,.8,3.6),0);t=mix(t*lum,(1,.38,.06),np.clip(k*1.0,0,1));t=mix(t,(1,.85,.35),np.where(h,1-sm(e,.0,1.5),0));return t
    if l==1:
        e,i,p,j,_=vor(38,5);r=R.uniform(0,1,38);t=mix(gb,ga,r[i])*(1+.05*pn(1,3,12)+.10*pn(2,20,90))[...,None];t=t*(1+.10*np.clip((np.roll(e,-1,0)-np.roll(e,1,0)),-1,1)*(e<7))[...,None]
        t=mix(t*lum,(.32,.5,.78),(1-sm(e,.3,2.0))*.8);t=mix(t,(1,1,1),sm(pn(4,18,80),.5,1.1)*.55);e2,*_=vor(150,8);t=mix(t,(.95,1,1),(1-sm(e2,.2,1.0))*.3);return t
    if l==2:
        t=np.zeros((256,256,3))+ga;q=(yy//32)*8+xx//32;r=R.uniform(.82,1.12,64)[q];t=t*r[...,None]*(1+.07*pn(1,2,7)+.14*pn(3,20,90))[...,None];a,b=yy%32,xx%32
        g=np.isin(q,R.choice(64,9,False));t=np.where((g&(a>3)&(a<28)&(b>3)&(b<28)&(a%4<2))[...,None],t*.35,t);hz=np.isin(q,R.choice(64,5,False));st=((a+b)//5)%2;zz=hz&(a>10)&(a<20)
        t=np.where((zz&(st==0))[...,None],(.95,.72,.12),np.where((zz&(st==1))[...,None],(.1,.1,.09),t));t[(a==0)|(b==0)]*=.35;t[(a==1)|(b==1)]*=1.3
        for u in(4,27):
            for w in(4,27): t[(a==u)&(b==w)]*=1.6;t[(a==u+1)&(b==w)]*=.5
        t=t*(1-.45*sm(pn(8,30,110),.6,1.3))[...,None];return t*lum
    if l==3:
        w=pn(1,40,200)*7;s=np.sin(2*np.pi*(yy*14+xx*4)/256+w*.55);t=mix(gb,ga,.5+.5*s)*(1+.05*pn(2,2,6)+.10*pn(3,30,120))[...,None]*lum;t=t*(1+.10*np.clip(np.roll(s,1,0)-s,-.4,.4)*2)[...,None]
        e,i,p,j,d=vor(90,4);r=R.uniform(0,3.6,90)[i];k=(d<r);t=np.where(k[...,None],t*.62,t);k=(np.roll(np.roll(d,-1,0),-1,1)<r-.3);t=np.where(k[...,None],np.array(ga)*1.12,t);return t
    if l==4:
        row=yy//16;b=(xx+(row%2)*8)%256;q=(row*16+b//16)%256;r=R.uniform(.8,1.25,256)[q];t=mix(gb,ga,(r-.8)/.45)*(1+.1*pn(1,2,8))[...,None];a,c=yy%16,b%16;t[(a==0)|(c==0)]*=.45;t=t*lum*1.35
        w=sm(pn(5,30,120),.35,.6);t=mix(t,np.array((.20,.30,.62))*(1+.25*pn(6,6,40))[...,None],w*.85);t=mix(t,(.55,.75,1),(np.abs(pn(5,30,120)-.42)<.05)*.6)
        k=(np.abs(xx-128)<1.6)&(yy%64<44);t=mix(t,(.25,.95,1),k*.9);k=(np.abs(xx-128)>=1.6)&(np.abs(xx-128)<5)&(yy%64<46);t=mix(t,(.1,.45,.7),k*.4);return t
    e,i,p,j,_=vor(46,7);r=R.uniform(0,1,46);t=mix(gb,ga,r[i])*(1+.14*pn(1,2,9)+.12*pn(2,20,90))[...,None]*lum;t=t*(.5+.5*sm(e,.5,2.2))[...,None]
    dx=np.minimum(xx%64,64-xx%64);dy=np.minimum(yy%64,64-yy%64);dd=np.minimum(dx,dy);nd=np.maximum(dx,dy);t=mix(t,(.6,.06,.08),(1-sm(dd,1,5))*.6);t=mix(t,(1,.32,.16),dd<1.2);t=mix(t,(.15,.03,.06),((dx**2+dy**2)<64));t=mix(t,(1,.6,.3),((dx**2+dy**2)<12)|(abs(np.hypot(dx,dy)-7)<.8));return t
def clouds(l):
    n,col,k0={0:(.35,(1,.45,.3),.75),1:(.2,(1,1,1),.8),2:(.1,(.52,.5,.22),.7),3:(.35,(1,.95,.86),.75),4:(.5,(.34,.33,.68),.5),5:(.15,(.8,.13,.16),.75)}[l]
    R=np.random.RandomState(l+90);X=np.fft.fft2(R.normal(size=(256,1280)));fy,fx=np.fft.fftfreq(256)[:,None],np.fft.fftfreq(1280)[None];f=np.hypot(fy,fx*7);f[0,0]=1;m=((f<.25)&(f>.012))/f**1.55;m[0,0]=0;x=np.fft.ifft2(X*m).real;x=x/x.std()
    y=np.arange(112)[:,None];return sm(x[:112],n,n+1.7)*k0*np.clip((y-8)/40.,0,1)*np.clip((112-y)/22.,.25,1),np.array(col)
def pano(l):
    v=S.LV[l];top,hor=np.array(v['top']),np.array(v['hor']);o=render(S.pano(l),cyl(0,-112,1280,112,4,FO),(0,0,0),16,sun=v['sun'],suncol=v['sc'],amb=v['am'],fog=hor,fogd=520)
    sky=top+(hor-top)*((np.arange(112)/110.).clip(0,1)**1.3)[:,None,None];sky=np.repeat(sky,1280,1);k,col=clouds(l);sky=sky*(1-k[...,None])+col*k[...,None]
    if l in(0,4,5):
        R=np.random.RandomState(l)
        for _ in range(330 if l==4 else 170): x,y,b=R.randint(0,1280),R.randint(0,84 if l==4 else 56),R.uniform(.25,1)*(1-k[0,0]*0);sky[y,x]=np.maximum(sky[y,x],b*np.array((1,.95,.9) if l!=4 else (.85,.95,1)))
    im=sky*(1-o[...,3:])+o[...,:3];hz=np.exp(-(111-np.arange(112))/3.2)[:,None,None]*.75;return im*(1-hz)+np.clip(hor*1.02,0,1)*hz
BANDS=[(7,256),(10,128),(14,128),(18,64),(24,64),(31,32),(41,32),(56,32),(80,16),(130,16)]
FOGD=78.
fogk=lambda z:1-np.exp(-z/FOGD)
def mips(t,hor):
    r=[];z0=2.
    for z1,n in BANDS:
        k=256//n;a=t.reshape(n,k,n,k,3).mean((1,3));f=fogk((z0+z1)/2);r.append(np.clip(a*(1-f)+hor*f,0,1));z0=z1
    return r
FS_=[0,8,14,21,30,42,58,85]            # distance (m) at which each fog step is sampled
FZ=[4,11,17,25,36,50,70,100]
def matlut(l):
    v=S.LV[l];hor=np.array(v['hor']);am=np.array((.40,.40,.46))*.55+np.array(v['am'])*.45;sc=np.array((1.0,.98,.95))*.55+np.array(v['sc'])*.45;o=np.zeros((len(MATS),16,8,3))
    for i,(c,em,t) in enumerate(MATS):
        c=np.array(c)*(np.array(v['tint']) if t else 1)
        for s in range(16):
            u=s/15.;k=c*em if em else c*(am*(.55+.45*min(1,u*2))+sc*max(0,(u-.12)/.88)*1.05)
            if not em and u>.86: k=k+(1-k)*(u-.86)*1.6*.6
            for f in range(8): g=fogk(FZ[f])*(.25 if em else .85);o[i,s,f]=np.clip(k,0,1)*(1-g)+hor*g
    return o
pb=bytearray();gb_=bytearray();lb=bytearray();palb=bytearray();shb=bytearray();prev=[];LP=[]
for l,v in enumerate(S.LV):
    hor=np.array(v['hor'],float);P=cached(f'pano{l}',lambda:pano(l));G=mips(np.clip(gtex(l),0,1),hor);L=matlut(l)
    px=[P.reshape(-1,3)]+[g.reshape(-1,3) for g in G]+[L.reshape(-1,3)];wt=[np.full(P.shape[0]*1280,1.)]+[np.full(g.shape[0]**2,w*65536./g.shape[0]**2) for g,w in zip(G,[1.6,.9,.6,.4,.4,.2,.2,.2,.1,.1])]+[np.full(L.size//3,11.)]
    pal=kmeans(np.concatenate(px),np.concatenate(wt),256-NF,FIX,it=12);Q=Pal(np.concatenate([[(0,0,0)],FIX,pal]));LP.append(Q);palb+=Q.raw()
    pq=Q.q(P,.04);pb+=pq.tobytes();gq=[Q.q(g,.018 if g.shape[0]>64 else .03) for g in G];gb_+=b''.join(x.tobytes() for x in gq);lb+=Q.q(L.reshape(-1,8,3),0).tobytes()
    X=Q.P;flat=lambda f:Q.q(f(X).reshape(1,-1,3),0).tobytes()
    shb+=flat(lambda c:c*.42)+flat(lambda c:np.clip(c*.72+np.array((.52,.24,.05)),0,1))+flat(lambda c:c*.45+np.array((.36,.36,.40))*.55)+flat(lambda c:c*.30+np.array((.0,.06,.08)))
    t=Q.P[gq[0]];save(np.concatenate([Q.P[pq][:,:1024],np.concatenate([t]*4,1)]),f'arena{l}.png');prev.append(Q.P[pq]);log('arena',l,v['n'])
save(np.concatenate(prev),'panoramas.png')
blob('pano_px',pb);blob('ground_px',gb_);blob('mat_lut',lb);blob('pal_level',palb);blob('fx_lut',shb)
arr('u32','band_z',[int(z*512) for z,_ in BANDS]);arr('u16','band_n',[n for _,n in BANDS]);H.append(f'#define NBAND {len(BANDS)}\n#define GROUND_SIZE {sum(n*n for _,n in BANDS)}\n#define LUT_SIZE {len(MATS)*128}')
# solid colour under the horizon, sun direction per sector (model shading), names
arr('u8','hor_col',[LP[l].near(np.array(S.LV[l]['hor'])*1.02)[0] for l in range(6)])
sd=[];
for v in S.LV: s=np.array(v['sun'],float);s=s/np.linalg.norm(s);s=s*.6+np.array((-.45,-.62,.7))/np.linalg.norm((-.45,-.62,.7))*.4;s/=np.linalg.norm(s);sd+=[int(round(x*127)) for x in s]
arr('s8','sun_dir',sd);C.append("const char* const lv_name[6]={"+",".join('"%s"'%v['n'] for v in S.LV)+"};");H.append("extern const char* const lv_name[6];")
# ================================================================== pictures
exec(open('tools/pics.py').read())
# ================================================================== tables
arr('s16','sintab',[round(32767*np.sin(i*2*np.pi/1024)) for i in range(1024+256)])
arr('u16','atantab',[round(np.arctan(i/2048)*65536/(2*np.pi)) for i in range(2049)]);arr('u16','sectab',[min(65535,round(32768/np.cos(np.arctan(i/2048)))) for i in range(2049)])
arr('s16','sky_x',[round(np.arctan((i-160+.5)/204.)*FO) for i in range(320)]);dd=[max(1,(i+.5)*32/512) for i in range(2048)];arr('u8','d_radar',[min(21,round(d*21/60)) for d in dd])
# ================================================================== samples (8-bit signed)
sn=['fire','fire2','efire','boom','bigboom','hit','ping','pickup','ricochet','missile','lock','alarm','select','launch','roar','v_ready','v_clear','v_warning','v_shield','v_over','v_win','v_missile'];sb=bytearray();off=[];ln=[];rt=[]
import music as MU
for n in sn:
    w=wave.open(('res/sfx/' if n[0:2]!='v_' else 'res/voice/')+n+'.wav');x=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float)/256;off.append(len(sb));ln.append(len(x));rt.append(round(w.getframerate()/22050*4096));sb+=np.clip(np.round(x),-127,127).astype(np.int8).tobytes()+b'\0\0'
for k in MU.DN: x=MU.DR[k].astype(int)-128;off.append(len(sb));ln.append(len(x));rt.append(round(MU.R/22050*4096));sb+=x.astype(np.int8).tobytes()+b'\0\0'
blob('pcm_data',sb);arr('u32','pcm_off',off);arr('u16','pcm_len',ln);arr('u16','pcm_rate',rt)
# ================================================================== write
open('res/assets.c','w').write('#include "assets.h"\n'+"\n".join(C)+"\n");open('src/assets.h','w').write("\n".join(H)+"\n")
s=['        .section .rodata'];tot=0
for n,b in BL.items(): open(f'res/{n}.bin','wb').write(b);s+=['        .align 4',f'        .global _{n}',f'_{n}:',f'        .incbin "res/{n}.bin"'];tot+=len(b);print(n,len(b)//1024,'KB')
s.append('        .align 4');open('res/blobs.s','w').write("\n".join(s)+"\n");log('done',tot//1024,'KB')
