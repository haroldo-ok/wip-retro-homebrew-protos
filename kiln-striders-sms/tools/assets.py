import sys;sys.path.insert(0,'tools')
from mechs import *;from PIL import Image
import struct
BG0=180          # sprites own tiles 0..179
FONT=204; PAN=244; NP=100; FLOOR=344; LIM=19 # LIM: 8x16 parts per frame
RP=[[1,2,3],[2,3,4,4],[6,7,8],[12,12,14],[14,14]]; RE=[[1,2,3],[2,3,4,4],[9,10,11],[13,13,14],[14,14]]
rgb=lambda c:np.array([(c>>8)&3,(c>>4)&3,c&3],float)/3
sms=lambda c:((c>>8)&3)|(((c>>4)&3)<<2)|((c&3)<<4)
ALL=[(r<<8)|(g<<4)|b for r in range(4) for g in range(4) for b in range(4)]
def planar(t): # t[...,8,8] -> bytes
    t=np.asarray(t,np.uint8).reshape(-1,8,8);o=np.zeros((len(t),8,4),np.uint8)
    for p in range(4):o[:,:,p]=(((t>>p)&1)<<np.arange(7,-1,-1)).sum(2)
    return o.tobytes()
# ---------- sprites -> 8x16 metasprites
def meta(im,ax,ay):
    best=None;H,W=im.shape
    for oy in range(16):
        parts=[]
        for y in range(oy-16,H,16):
            band=np.zeros((16,W),np.uint8);a=max(0,y);z=min(H,y+16)
            if z<=a:continue
            band[a-y:z-y]=im[a:z];occ=np.where(band.any(0))[0];x=-9
            for c in occ:
                if c>=x+8 or x<0:
                    x=min(c,W-8);parts.append((x,y,band[:,x:x+8].copy()))
        if best is None or len(parts)<len(best):best=parts
    d=bytes([len(best)])+b''.join(struct.pack('bb',x-ax,y-ay) for x,y,_ in best)
    return d+b''.join(planar(np.stack([p[:8],p[8:]])) for _,_,p in best),len(best)
frames=[];mx=[LIM,LIM];NK=5
def fit(m,yaw,elev,ppu,ramp,edge=True):
    while 1:
        d,n=meta(sprite(m,yaw,elev,ppu,ramp,edge=edge),32,70)
        if n<=LIM:return d
        ppu*=.97
for k in range(4):
    for p in POSES:frames.append(fit(mech(k,p),0,.24,16.3,RP))
EP=['idle','walkA','dash','fire','hit','melee','guard'];SZ=[14.5,9.5,6.2]
for k in range(NK):
    for p in EP:
        m=mech(k,p)
        for s in range(3):
            for a in range(5):frames.append(fit(m,a*np.pi/4,.16,SZ[s]*(1.12 if k==4 else 1),RE,s<2))
# cover: one model per arena, three sizes
def stack(a):
    m=Mesh()
    if a==0:m.box((0,.2,0),(1.5,.4,1.5),0,(.9,.9));m.rod((0,.4,0),(0,3.4,0),.62,.45,1,10);m.rod((0,3.2,0),(0,3.7,0),.62,.62,0,10,4);m.rod((0,1.4,0),(0,1.7,0),.62,.6,3,10)
    elif a==1:
        for i in range(4):m.box((0,.35+.7*i,0),(1.45-.25*i,.7,1.45-.25*i),1,(.95,.95))
        m.rod((0,2.8,0),(0,3.8,0),.07,.05,0,5);m.box((.28,3.5,0),(.5,.4,.06),3)
    elif a==2:
        m.box((0,.8,0),(1.5,1.55,1.5),1);m.box((0,2.4,0),(1.5,1.5,1.5),3)
        for x in(-.5,0,.5):m.box((x,.8,-.78),(.12,1.4,.08),0);m.box((x,2.4,-.78),(.12,1.35,.08),0)
        m.box((0,3.2,0),(1.3,.12,1.3),0)
    else:
        m.rod((0,0,0),(0,.5,0),.75,.6,0,8);m.rod((0,.5,0),(0,3.1,0),.4,.4,1,8)
        for y in(1.0,2.0,3.0):m.rod((0,y,0),(0,y+.35,0),.68,.68,0,8);m.rod((0,y+.35,0),(0,y+.5,0),.5,.5,4,8)
    return m.pack()
RS=[[1,2,3],[2,3,4],[2,3],[15,15],[14]]
fx=[];fxi={}
def addfx(name,im,ax,ay):
    """im multiple of 8x16 cells"""
    H,W=im.shape;fxi[name]=len(fx)//2
    for y in range(0,H,16):
        for x in range(0,W,8):fx.extend([im[y:y+8,x:x+8],im[y+8:y+16,x:x+8]])
covers=[]
for a in range(4):
    fx.clear();fxi.clear();st=stack(a)
    addfx('ST2',sprite(st,0,.2,12,RS,W=16,H=48,foot=47),8,47)
    addfx('ST1',sprite(st,0,.2,8,RS,W=16,H=32,foot=31),8,31)
    addfx('ST0',sprite(st,0,.2,4.2,RS,W=8,H=16,foot=15),4,15)
    covers.append(planar(np.stack(fx)))
stfx=dict(fxi);fx.clear();fxi.clear()
def ball(r,cols,W=8,H=16,squash=1):
    y,x=np.mgrid[0:H,0:W]+.5;d=np.hypot(x-W/2,(y-H/2)/squash)/r;i=np.zeros((H,W),np.uint8)
    for t,c in zip((1,.72,.4),cols):i[d<=t]=c
    return i
addfx('SHB',ball(4,(6,8,4)),0,0);addfx('SHS',ball(2.2,(8,4,4)),0,0)
addfx('EHB',ball(4,(15,14,4)),0,0);addfx('EHS',ball(2.2,(15,14,4)),0,0)
addfx('BOOM',ball(7.9,(15,14,4),16,16),0,0);addfx('PUFF',ball(3.5,(3,4,4)),0,0)
a=np.zeros((16,8),np.uint8)
for y in range(16):
    w=int(8-abs(y-7.5));a[y,:max(1,w)]=14
    a[y,max(0,w-1)]=15
addfx('ARR',a,0,0);addfx('ARL',a[:,::-1],0,0)
sh=np.zeros((16,8),np.uint8);sh[6:10]=1;sh[6:10:2,1::2]=0;sh[7:10:2,::2]=0;addfx('SHD',sh,0,0)
def art(rows,cmap):
    a=np.zeros((16,8),np.uint8)
    for y,r in enumerate(rows):
        for x,c in enumerate(r):a[y+16-len(rows),x]=cmap.get(c,0)
    return a
cm={'#':1,'w':4,'y':14,'r':15,'g':3,'d':2}
addfx('FIRE',art(['...r....','..rr..r.','.rry.rr.','.ryyrrr.','rryyyyrr','ryywwyyr','ryywwyyr','.rywwyr.','..rrrr..'],cm),0,0)
addfx('ITR',art(['.wwwwww.','wwwrrwww','wwwrrwww','wrrrrrrw','wrrrrrrw','wwwrrwww','wwwrrwww','.wwwwww.','..gggg..','...dd...'],cm),0,0)
addfx('ITF',art(['.yyyyyy.','yyyrryyy','yyrrryyy','yrrrrryy','yrrwwrry','yrrwwrry','yyrrrryy','.yyyyyy.','..gggg..','...dd...'],cm),0,0)
addfx('ITO',art(['.rrrrrr.','rrrrwwrr','rrrwwrrr','rrwwwwrr','rrrwwwrr','rrrwwrrr','rrwwrrrr','.rrrrrr.','..gggg..','...dd...'],cm),0,0)
addfx('WARN',art(['.######.','#rrrrrr#','#rryyrr#','#rryyrr#','#rryyrr#','#rryyrr#','#rryyrr#','#rrrrrr#','#rryyrr#','#rryyrr#','#rrrrrr#','.######.'],cm),0,0)
fxi.update(stfx)
fxb=planar(np.stack(fx));print('fx tiles',len(fx),'max parts',mx,'frame bytes',sum(map(len,frames)))
# ---------- arenas
def cluster(cells,K,it=25):
    """cells [n,8,8,3] -> centroids, idx, flips(1=h,2=v)"""
    n=len(cells);F=np.stack([cells,cells[:,:,::-1],cells[:,::-1],cells[:,::-1,::-1]],1).reshape(n,4,192).astype(np.float32)
    C=F[:1,0].copy()
    def dist(c):return np.maximum(0,(F**2).sum(2)[:,:,None]-2*F@c.T+(c**2).sum(1))
    md=dist(C).min((1,2))
    while len(C)<K:
        j=md.argmax();C=np.vstack([C,F[j,0][None]]);md=np.minimum(md,dist(C[-1:]).min((1,2)))
    for _ in range(it):
        D=dist(C).reshape(n,-1);b=D.argmin(1);fl,ix=b//K,b%K
        X=F[np.arange(n),fl]
        for k in range(K):
            s=ix==k
            if s.any():C[k]=X[s].mean(0)
    D=dist(C).reshape(n,-1);b=D.argmin(1);fl,ix=b//K,b%K;e=D[np.arange(n),b]
    for k in range(K): # medoid keeps edges crisp
        s=np.where(ix==k)[0]
        if len(s):C[k]=F[s[e[s].argmin()],fl[s[e[s].argmin()]]]
    return C.reshape(K,8,8,3),ix,fl,e.mean()
def pickpal(px,fixed,nfree):
    A=np.array([rgb(c) for c in ALL]);D=((px[:,None]-A[None])**2).sum(2);cur=np.full(len(px),9.)
    for c in fixed:cur=np.minimum(cur,((px-rgb(c))**2).sum(1))
    out=[]
    for _ in range(nfree):
        g=np.minimum(cur[:,None],D).sum(0).argmin();out.append(ALL[g]);cur=np.minimum(cur,D[:,g])
    return out
def topal(x,pal,allow):
    P=np.array([rgb(pal[i]) for i in allow]);return np.array(allow)[((x[...,None,:]-P)**2).sum(-1).argmin(-1)].astype(np.uint8)
def ringpos(a,r):return V(np.sin(a)*r,0,np.cos(a)*r)
def place(M,sub,a,r):sub.xform(rotY(a),ringpos(a,r));M.join(sub)
TAU=2*np.pi
def arena0(): # GLAZEWORKS: bottle kilns and stacks at dusk
    M=Mesh()
    for i in range(16):
        a=TAU*(i+.5)/16;s=Mesh();r=[(0,5.5),(3,6),(8,4),(13,1.8),(16,1.5),(17,2)] if i%2 else [(0,3.5),(2,4),(6,2.6),(10,1.2),(11.5,1.4)]
        for (y0,r0),(y1,r1) in zip(r,r[1:]):s.rod((0,y0,0),(0,y1,0),r0,r1,0 if i%2 else 1,14)
        if i%4==1:s.box((0,1.5,-6),(3,3,1),3)
        place(M,s,a,62)
    for i in range(8):
        s=Mesh();s.box((0,2.5,0),(17,5,6),2);s.box((0,6,0),(17,2,6),1,(1,.05))
        for x in(-6,-2,2,6):s.box((x,2.5,-3.1),(1.6,1.6,.4),3)
        place(M,s,TAU*i/8,70)
    for i in range(8):
        s=Mesh();s.rod((0,0,0),(0,19,0),1.4,.9,2,8);s.rod((0,18,0),(0,19.5,0),1.2,1.2,3,8);place(M,s,TAU*(i+.28)/8,85)
    return M.pack(),[(.75,.33,.2),(.55,.25,.3),(.35,.2,.35),(1,.8,.2)],[(0,0x102),(24,0x213),(38,0x311),(46,0x320),(51,0x331)],(-.6,.5,.7),0x210,[0x100,0x110,0x210,0x211,0x321]
def arena1(): # SALT TERRACE: stepped white pans and wind towers by day
    M=Mesh()
    for i in range(12):
        s=Mesh()
        for j in range(4):s.box((0,1.2+2.4*j,j*1.5),(18-4*j,2.4,10-2*j),0,(.94,.94))
        place(M,s,TAU*i/12,66)
    for i in range(12):
        s=Mesh();s.rod((0,0,0),(0,12,0),1.0,.5,1,8);y=13
        if i%2:
            for q in range(4):
                b=q*TAU/4+.5;e=V(np.cos(b)*5,13+np.sin(b)*5,-1);s.rod((0,13,-1),e,.25,.7,2,4)
            s.ball((0,13,-1),1,3,8,5)
        else:s.box((0,13,0),(4.5,2.4,4.5),2,(.2,.2))
        place(M,s,TAU*(i+.5)/12,60)
    return M.pack(),[(.95,.95,1),(.7,.75,.85),(.95,.45,.3),(.9,.8,.3)],[(0,0x013),(16,0x023),(30,0x123),(42,0x233),(50,0x333)],(-.7,.8,-.3),0x233,[0x122,0x222,0x223,0x233,0x333]
def arena2(): # NIGHT DOCK: gantry cranes over cold water
    M=Mesh()
    for i in range(8):
        s=Mesh()
        for x in(-5,5):
            s.rod((x,0,0),(x*.8,14,0),.55,.55,0,4);s.rod((x,0,5),(x*.8,14,5),.5,.5,0,4)
        s.box((0,14.5,2),(20,1.6,3),1);s.box((7,16.5,2),(3,2.5,3),2);s.rod((-7,14,1),(-7,8,1),.2,.2,1,4);s.box((-7,7,1),(4,2.4,3),2);s.rod((0,15,2),(9,20,2),.3,.3,1,4);s.box((9,20,2),(1,1,1),3)
        place(M,s,TAU*(i+.5)/8,64)
    for i in range(16):
        s=Mesh()
        for j in range(3):
            for x in range(3-j):s.box((x*5-5+j*2.5,1.3+2.6*j,0),(4.7,2.5,4),2 if(i+j+x)%2 else 1)
        if i%2:s.box((0,4,-2.2),(1,1,.4),3)
        place(M,s,TAU*i/16,58)
    return M.pack(),[(.35,.5,.7),(.25,.4,.65),(.15,.55,.55),(.7,1,1)],[(0,0x000),(20,0x001),(36,0x002),(46,0x012),(51,0x013)],(.5,.7,-.6),0x012,[0x001,0x002,0x012,0x013,0x023]
def arena3(): # CRUCIBLE: giant half-buried gears round a glowing pit rim
    M=Mesh()
    for i in range(8):
        s=Mesh();R=9;n=16;pts=[V(np.cos(t)*R,3+np.sin(t)*R,0) for t in np.arange(n)*TAU/n]
        for j in range(n):
            s.rod(pts[j],pts[(j+1)%n],1.4,1.4,0,5)
            t=(j+.5)*TAU/n;c=V(np.cos(t)*(R+1.5),3+np.sin(t)*(R+1.5),0);s.box(c,(1.8,1.8,2),0)
        for j in range(3):
            t=j*np.pi/3+.3;s.rod(V(-np.cos(t)*R,3-np.sin(t)*R,0),V(np.cos(t)*R,3+np.sin(t)*R,0),.7,.7,1,5)
        s.ball((0,3,-.5),2.3,3,8,5);place(M,s,TAU*i/8,62)
    for i in range(16):
        s=Mesh();h=[7,11,5,14][i%4];s.box((0,h/2,0),(9,h,6),2,(.25,.3),(1.5,0));place(M,s,TAU*(i+.5)/16,76)
    return M.pack(),[(.6,.35,.3),(.8,.5,.35),(.35,.12,.12),(1,.75,.1)],[(0,0x000),(18,0x100),(32,0x200),(43,0x300),(50,0x310)],(.4,.6,.6),0x200,[0x000,0x100,0x200,0x210,0x310]
pans=[];show=[]
AMBER,RED=0x320,0x300
floorC=np.load('gen/floorC.npy').reshape(-1,8,8)+2
for A in(arena0,arena1,arena2,arena3):
    M,mats,sky,sun,gnd,fl=A();ss=3
    ax=(np.arange(1024*ss)+.5)/ss*TAU/1024;yy=(84-(32+(np.arange(64*ss)+.5)/ss))/163
    AX,Y=np.meshgrid(ax,yy);D=np.stack([np.sin(AX),Y,np.cos(AX)],-1).reshape(-1,3).astype(np.float32);D/=np.linalg.norm(D,axis=1,keepdims=True)
    m,l,t=M.shade(np.tile(V(0,4.27,0),(len(D),1)),D,sun,amb=.35)
    yp=np.repeat((np.arange(64*ss)+.5)/ss,1024*ss);im=np.zeros((len(D),3))
    for y0,c in sky:im[yp>=y0]=rgb(c)
    im[yp>=52]=rgb(gnd);h=m>=0;mc=np.array(mats)
    im[h]=np.clip(mc[m[h]]*(np.where(m[h]==3,1.2,l[h]*1.25)[:,None]),0,1)
    im=im.reshape(64,ss,1024,ss,3).mean((1,3))
    fixed=[0,0x333]+fl;free=pickpal(im.reshape(-1,3)[::3],fixed+[sky[0][1]],6)
    pal=[0,0x333]+fl+[sky[0][1]]+free+[AMBER,RED];assert len(pal)==16
    allow=list(range(16))
    cells=im.reshape(8,8,128,8,3).transpose(0,2,1,3,4).reshape(-1,8,8,3)
    q=topal(cells,pal,allow);PR=np.array([rgb(c) for c in pal])
    C,ix,flp,e=cluster(PR[q],NP-1);T=topal(C,pal,allow);T=np.concatenate([T,np.full((1,8,8),7,np.uint8)]) # last=solid sky
    mp=(ix+PAN)|((flp&1)<<9)|((flp>>1)<<10);mp=mp.reshape(8,128);mp=np.hstack([mp,mp[:,:32]])
    pans.append((pal,planar(T),mp.astype('<u2').tobytes()))
    R=np.zeros((64,1024),np.uint8)
    for i in range(1024):
        t=T[ix[i]];t=t[:,::-1] if flp[i]&1 else t;t=t[::-1] if flp[i]&2 else t
        y,x=divmod(i,128);R[y*8:y*8+8,x*8:x*8+8]=t
    show+=[(im*255).astype(np.uint8),(PR[R]*255).astype(np.uint8)];print('pan',e)
Image.fromarray(np.vstack(show)).save('shots/pans.png')
# ---------- font 5x7 (own design) 
F={'A':'0E11111F111111','B':'1E11111E11111E','C':'0E11101010110E','D':'1E11111111111E','E':'1F10101E10101F','F':'1F10101E101010','G':'0E11101713110F','H':'1111111F111111','I':'0E04040404040E','J':'0702020202120C','K':'11121418141211','L':'1010101010101F','M':'111B1515111111','N':'11191513111111','O':'0E11111111110E','P':'1E11111E101010','Q':'0E11111115120D','R':'1E11111E141211','S':'0F10100E01011E','T':'1F040404040404','U':'1111111111110E','V':'11111111110A04','W':'11111115151B11','X':'11110A040A1111','Y':'11110A04040404','Z':'1F01020408101F','0':'0E13151519110E','1':'040C040404040E','2':'0E11010608101F','3':'1E01010E01011E','4':'02060A121F0202','5':'1F101E0101110E','6':'0608101E11110E','7':'1F010204080808','8':'0E11110E11110E','9':'0E11110F01020C'}
def glyph(s):return np.array([[int(F[s][2*r:2*r+2],16)>>(4-c)&1 for c in range(5)] for r in range(7)])
font=[np.zeros((8,8),np.uint8)]
for ch in '0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ':
    g=glyph(ch);t=np.zeros((8,8),np.uint8);t[0:7,1:6]=g;t[0:7,2:7]|=g.astype(np.uint8);font.append(t)
bar=np.zeros((8,8),np.uint8);bar[1:6]=14;bar[1]=1;be=np.zeros((8,8),np.uint8);be[1:6]=15;be[2:5]=0;dash=np.zeros((8,8),np.uint8);dash[3:5,1:7]=1
font+=[bar,be,dash];assert len(font)==40
# ---------- title: 3D letters + two machines on the slab
def title():
    M=Mesh();txt='KILNSTRIDERS';M2=[]
    for i,ch in enumerate(txt):
        g=glyph(ch)
        for r in range(7):
            c=0
            while c<5:
                if g[r,c]:
                    e=c
                    while e<5 and g[r,e]:e+=1
                    M.box(((i*6+(c+e)/2-35.5)*.132,4.95-r*.21,0),((e-c)*.132,.21,.4),5)
                    c=e
                else:c+=1
    for k,p,x,z,yaw in((0,'fire',-2.4,.2,2.55),(2,'fire',2.5,.4,-2.6)):
        m=mech(k,p);m.xform(rotY(yaw),(x,0,z));m.mats=[a+(10 if k else 0) for a in m.mats];M.join(m)
    for x in range(-7,7):
        for z in range(-3,14):M.box((x*2+1,-.1,z*2),(2,.2,2),6+((x+z)&1))
    for x in(-9,-4.6,0,4.6,9):
        for (y0,r0),(y1,r1) in zip([(0,1.7),(1,1.9),(3,1.1),(5,.5)],[(1,1.9),(3,1.1),(5,.5),(5.4,.6)]):M.rod((x,y0,15),(x,y1,15),r0,r1,8,12)
    M.pack();ss=4;x=((np.arange(256*ss)+.5)/ss-128)/210;y=(100-(np.arange(192*ss)+.5)/ss)/210;X,Y=np.meshgrid(x,y)
    D=np.stack([X,Y,np.ones_like(X)],-1).reshape(-1,3).astype(np.float32);D/=np.linalg.norm(D,axis=1,keepdims=True)
    m,l,t=M.shade(np.tile(V(0,2.6,-8.6),(len(D),1)),D,(-.5,.9,-.7),amb=.3)
    mc={0:(.35,.35,.4),1:(.85,.85,.85),2:(.95,.35,.1),3:(1,.8,.1),4:(1,1,.3),5:(1,.75,.15),6:(.45,.2,.25),7:(.25,.1,.2),8:(.6,.25,.3),10:(.35,.35,.4),11:(.85,.85,.85),12:(.1,.65,.75),13:(1,.8,.1),14:(1,1,.3)}
    im=np.zeros((len(D),3));yp=np.repeat((np.arange(192*ss)+.5)/ss,256*ss)
    for y0,c in((0,0x001),(40,0x101),(64,0x102),(84,0x201),(98,0x310)):im[yp>=y0]=rgb(c)
    mc=np.array([mc.get(i,(0,0,0)) for i in range(15)]);h=m>=0;im[h]=np.clip(mc[m[h]]*(l[h]*1.25)[:,None],0,1)
    im=im.reshape(192,ss,256,ss,3).mean((1,3));im[164:]*=.25;im[176:]=0
    pal=[0,0x333]+pickpal(im.reshape(-1,3)[::2],[0,0x333],14);PR=np.array([rgb(c) for c in pal])
    cells=im.reshape(24,8,32,8,3).transpose(0,2,1,3,4).reshape(-1,8,8,3);q=topal(cells,pal,list(range(16)))
    C,ix,fl,e=cluster(PR[q],400,12);T=topal(C,pal,list(range(16)));R=np.zeros((192,256),np.uint8)
    for i in range(768):
        t=T[ix[i]];t=t[:,::-1] if fl[i]&1 else t;t=t[::-1] if fl[i]&2 else t;yy,xx=divmod(i,32);R[yy*8:yy*8+8,xx*8:xx*8+8]=t
    Image.fromarray(np.hstack([(im*255).astype(np.uint8),(PR[R]*255).astype(np.uint8)])).resize((1024,384),0).save('shots/title.png')
    slot=np.where(np.arange(400)<FONT,np.arange(400),np.arange(400)+40);mp=slot[ix]|((fl&1)<<9)|((fl>>1)<<10)
    return pal,planar(T),mp.astype('<u2').tobytes()
tp,tt,tm=title()
# ---------- pack banks. 0-1 fixed code, 2 combat, 3 menus, 4..54 floor, 55 sine products, rest data
NB=128;rom={};free={b:0 for b in range(56,NB)};buf={b:bytearray(16384) for b in free}
def put(d):
    for b in free:
        if free[b]+len(d)<=16384:
            o=free[b];buf[b][o:o+len(d)]=d;free[b]+=len(d);return b,0x8000+o
    raise SystemExit('ROM full, need %d'%len(d))
tl=[(put(tt),tm)];tt_=tl[0][0];tm_=put(tm);pp=[(p,put(t),put(m)) for p,t,m in pans];order=sorted(range(len(frames)),key=lambda i:-len(frames[i]));loc=[0]*len(frames)
for i in order:loc[i]=put(frames[i])
cb=[put(fxb),put(planar(np.stack(font))),put(planar(floorC))]
cb.append(put(b''.join(struct.pack('<BH',a,b) for a,b in loc)))
cb+=[put(c) for c in covers]
mulb=bytes((m*v+32)>>6 for m in range(64) for v in range(256))
print('data used',sum(free.values()),'of',len(free)*16384)
open('gen/data.bin','wb').write(open('gen/floor.bin','rb').read()+mulb+b''.join(bytes(buf[b]) for b in sorted(buf)))
arr=lambda n,d,t='unsigned char':'const %s %s[]={%s};\n'%(t,n,','.join(map(str,d)))
h='#define NPAN %d\n'%NP+'#define MAXP %d\n#define MAXE %d\n#define NFX %d\n#define T_FONT %d\n#define T_PAN %d\n#define T_FLOOR %d\n#define T_SKY %d\n'%(*mx,len(fx),FONT,PAN,FLOOR,PAN+NP-1)
h+=''.join('#define FX_%s %d\n'%(k,v*2+(0 if k[:2]=='ST' else 22)) for k,v in fxi.items())
c=''
c+=arr('com_bank',[a for a,_ in cb])+arr('com_ptr',[b for _,b in cb],'unsigned int')
c+=arr('pan_pal',[sms(x) for p in pp for x in p[0]])
c+=arr('pan_tb',[p[1][0] for p in pp])+arr('pan_tp',[p[1][1] for p in pp],'unsigned int')+arr('pan_mb',[p[2][0] for p in pp])+arr('pan_mp',[p[2][1] for p in pp],'unsigned int')
c+=arr('title_pal',[sms(x) for x in tp])+'const unsigned char title_tb=%d,title_mb=%d;const unsigned int title_tp=%d,title_mp=%d;\n'%(tt_[0],tm_[0],tt_[1],tm_[1])
c+=arr('sin64',[int(round(64*np.sin(i*TAU/256))) for i in range(320)],'signed char')
# projection by camera depth in quarter units: scale*8, foot y
S=[min(255,int(8*163/max(i/4,6))) for i in range(256)]
c+=arr('sc16',S)+arr('footy',[min(191,int(round(84+4.27*163/max(i/4,6.5)))) for i in range(256)])
assert mx[0]*4+mx[1]*4+len(fx)+22<=FONT
sys.path.insert(0,'tools')
import music;c='#include "assets.h"\n'+c+music.build(arr)
open('gen/assets.c','w').write(c);open('gen/assets.h','w').write(h+'extern const unsigned char com_bank[],pan_pal[],pan_tb[],pan_mb[],title_pal[],title_tb,title_mb,sc16[],footy[];extern const unsigned int com_ptr[],pan_tp[],pan_mp[],title_tp,title_mp;extern const signed char sin64[];\n'+music.HDR)
