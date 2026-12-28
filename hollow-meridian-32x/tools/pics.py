# executed inside art.py: title, ending, logo, cockpit, fonts, small sprites
def title_scene():
    m=Mesh();n=44
    for i in range(n):
        for j in range(40):
            f=lambda i,j:((j-20)*6.5*(1+i*.05),6+i*8,((i/n)**2.2)*165+((j-20)/16)**2*(2+i*1.6))
            g=.82+.34*((i*7+j*13)%5)/5;m.quad(f(i,j),f(i,j+1),f(i+1,j+1),f(i+1,j),(.42*g,.24*g,.42*g))
            if (i*5+j*3)%23==0 and i>6: x,y,z=f(i+.5,j+.5);m.box(x-1.2,x+1.2,y-1,y+1,z,z+1.6+i%3,(1,.75,.35),.8,t=.7)
        m.group()
    Z=lambda x,y:(((y-6)/8/n)**2.2)*165+((x/13)/8)**2*(2+(y/8)*1.6)
    for x,y,s,o in((-18,44,3.4,M.stack),(16,50,4.2,M.spire),(29,62,5,M.pylon),(-33,62,5.2,M.shard),(-52,90,7,M.gate),(48,98,8,M.spire),(4,120,9,M.gate)): m.add(o(),(x,y,Z(x,y)),.3,s)
    m.add(M.warden(),(-10.5,27,.6),np.pi-.6,1.35);m.add(M.tempest(),(15.5,40,6.5),np.pi+.75,1.25)
    m.add(M.scarab(),(-3.0,13.0,.1),np.pi-.5,1.5);m.add(M.lancer(),(6.2,16.5,2.6),np.pi+.7,1.5);m.add(M.talon(),(3.0,8.2,.05),-.55,1.45)
    r=render(m,persp(320,224,225,160,136,.02,4),(0,0,2.0),16,sun=(-.55,-.5,.65),suncol=(1.1,.88,.7),amb=(.36,.28,.45),fog=(.42,.14,.34),fogd=150)
    y=np.linspace(0,1,224)[:,None,None];return r[...,:3]+(1-r[...,3:])*(np.array((.04,.0,.10))*(1-y)+np.array((.45,.15,.35))*y)
def ending():
    m=Mesh();S.ridge(m,None,150,190,6,20,30,(.35,.3,.6),11);S.ridge(m,None,80,110,2,7,34,(.25,.2,.4),12)
    for y in range(0,16):
        for x in range(-18,18): m.quad((x*8,y*8,0),(x*8+8,y*8,0),(x*8+8,y*8+8,0),(x*8,y*8+8,0),(.3,.25,.45) if (x+y)%2 else (.25,.2,.4))
        m.group()
    m.ball((40,300,55),45,24,16,(1,.85,.5),1.0);m.torus((40,300,55),80,3,(.2,.4,1),40,5,(.8,.8,1))
    m.add(M.courier(),(3.4,11,1.5),.5,1.7);m.add(M.talon(),(-3.2,10.5,0),.35,1.5);m.add(M.gate(),(-9.5,24,0),.2,3.4);m.add(M.gate(),(-1,48,0),.1,3.4);m.add(M.spire(),(14,40,0),0,3);m.add(M.pylon(),(-24,46,0),0,3)
    o=render(m,persp(320,224,225,160,150,0,4),(0,0,1.8),16,sun=(.4,-.5,.6),suncol=(1,.9,.8),amb=(.4,.38,.55),fog=(.7,.45,.5),fogd=200)
    y=np.linspace(0,1,224)[:,None,None];return o[...,:3]+(1-o[...,3:])*(np.array((.1,.1,.4))*(1-y)+np.array((1,.65,.5))*y)
def hangar():            # backdrop for the machine viewer
    m=Mesh();m.quad((-40,2,0),(40,2,0),(40,30,0),(-40,30,0),(.34,.36,.44));m.group()
    for i in range(-10,11): m.box(i*2-.03,i*2+.03,2,30,0,.012,(.16,.17,.22));m.group()
    for i in range(1,15): m.box(-24,24,i*2-.03,i*2+.03,0,.012,(.16,.17,.22));m.group()
    m.quad((-40,17,0),(40,17,0),(40,17,20),(-40,17,20),(.26,.28,.36));m.group()
    for x in range(-14,15,4):
        m.box(x-.35,x+.35,15.8,17,0,12,(.42,.44,.52));m.box(x-.12,x+.12,15.6,15.8,.6,8,(.2,.9,.95) if x%8 else (1,.6,.15),.9);m.group()
    m.prism(0,5.8,0,.08,2.25,2.1,28,(.5,.52,.6));m.group();m.torus((0,5.8,.09),2.02,.035,(0,0,1),32,4,(1,.6,.15),1.0);m.group()
    o=render(m,persp(320,224,204,160,92,0,4),(0,0,1.9),16,sun=(-.3,-.5,.8),suncol=(.75,.78,.85),amb=(.30,.32,.42),fog=(.05,.06,.12),fogd=26);return o[...,:3]
def logo():
    im=np.zeros((88,320,4))
    for txt,cy,Wd in(('HOLLOW',24,206),('MERIDIAN',64,276)):
        t,w=S.letters(txt,None,(.45,.05,.12),1.9);p=Mesh();s=Wd/w;p.add(t,(-w/2,225/s,-3.5),0)
        lo=render(p,persp(320,88,225,160,cy+5*s,0,4),(0,0,-5.4),16,sun=(-.4,-1,.5),suncol=(.8,.75,.75),amb=(.4,.35,.4),shadow=0);im=im*(1-lo[...,3:])+lo
    return im
TI,EN,HA,LG=[cached(n,f) for n,f in(('title',title_scene),('ending',ending),('hangar',hangar),('logo',logo))]
LM=matlut(0).reshape(-1,3)      # the hangar shows the machines too: neutral light, no fog
def hanglut():
    o=np.zeros((len(MATS),16,8,3))
    for i,(c,em,t) in enumerate(MATS):
        c=np.array(c)
        for s in range(16):
            u=s/15.;k=c*em if em else c*(np.array((.62,.63,.72))*(.55+.45*min(1,u*2))+max(0,(u-.12)/.88)*1.15)
            if not em and u>.86: k=k+(1-k)*(u-.86)
            o[i,s,:]=np.clip(k,0,1)
    return o
HL=hanglut();pp=bytearray();pq_=bytearray();sq=bytearray()
for n,im,ex in(('title',TI,None),('ending',EN,None),('hangar',HA,HL)):
    lgx=un(LG)[LG[...,3]>.4];X=im.reshape(-1,3) if n!='title' else np.concatenate([im.reshape(-1,3),np.repeat(lgx,3,0)]);w=np.ones(len(X))
    if ex is not None: X=np.concatenate([X,ex[:,:,0].reshape(-1,3)]);w=np.concatenate([w,np.full(ex[:,:,0].size//3,26.)])
    P_=Pal(np.concatenate([[(0,0,0)],FIX,kmeans(X,w,176,FIX,it=16)]));q=P_.q(im,.04);pp+=q.tobytes();pq_+=P_.raw();sq+=P_.q((P_.P*.42).reshape(1,-1,3),0).tobytes();save(P_.P[q],n+'.png')
    if n=='title': TP=P_
    if ex is not None: blob('hang_lut',P_.q(ex.reshape(-1,8,3),0).tobytes())
q=TP.q(un(LG),.03);a=LG[...,3];q[a<.5]=0;k=q>0;e=np.zeros_like(k)
for dy in(-1,0,1,2):
    for dx in(-1,0,1,2): e|=np.roll(np.roll(k,dy,0),dx,1)
q[e&~k]=1;blob('logo_px',q.tobytes());blob('pic_px',pp);blob('pal_pic',pq_);blob('pic_shade',sq)
# ------------------------------------------------ cockpit in 256 colours
yy,xx=np.mgrid[0:224,0:320].astype(float);R=np.random.RandomState(3);br=np.repeat(R.normal(size=(224,1)),320,1)*.012+R.normal(size=(224,320))*.010
K=np.full((224,320),-1.0);wv=np.zeros(224,int)                       # -1 = window; otherwise metal brightness 0..1
for y in range(224): wv[y]=min(16+max(0,(38-y))+max(0,(y-152)),40) if 16<=y<176 else 160
xm=np.minimum(xx,319-xx);W2=wv[:,None]
pil=(yy>=16)&(yy<176)&(xm<W2);pb_=.16+.62*np.exp(-((xm-6.5)/6.0)**2)+.10*np.cos((yy-60)/45);pb_=np.where(xm>=16,.20+.12*(1-np.abs(yy-96)/80),pb_);K[pil]=pb_[pil]
ed=W2-xm;K[pil&(ed<=1)]=.0;K[pil&(ed>1)&(ed<=2)]=.95;K[pil&(ed>2)&(ed<=3)]=.6;K[pil&(ed>3)&(ed<=4)]=.12
for y in range(40,170,32): m=pil&(yy==y)&(xm<14);K[m]=.03;m=pil&(yy==y+1)&(xm<14);K[m]=.8
def rivet(x,y):
    for dx in range(-2,3):
        for dy in range(-2,3):
            if dx*dx+dy*dy<=5: K[y+dy,x+dx]=.5-.22*(dx+dy) if dx*dx+dy*dy<5 else .08
for y in range(50,170,32):
    for x in(5,314): rivet(x,y)
top=yy<16;K[top]=(.10+.03*yy)[top];K[12]=.55;K[13]=.85;K[14]=.35;K[15]=.03
d=yy-176;dash=yy>=176;K[dash]=(.52-.0075*d+.05*np.cos(xx*.05)+.04*np.sin(xx*.21))[dash];K[176]=1.;K[177]=.8;K[178]=.55;K[179]=.1;K[223]=.02
def recess(x0,x1,y0,y1): K[y0-3:y1+3,x0-3:x1+3]=.12;K[y1+2,x0-3:x1+3]=.8;K[y0-3:y1+3,x1+2]=.72;K[y0-1:y1+1,x0-1:x1+1]=.02;K[y0:y1,x0:x1]=.045
recess(24,128,184,218);recess(192,296,184,218)
for x in(9,310):
    for y in(188,212): rivet(x,y)
for x0 in(131,185):
    for i in range(4): K[193+i*4:195+i*4,x0:x0+4]=.03;K[195+i*4,x0:x0+4]=.75
RR=np.hypot(xx-159.5,yy-199.5);ring=(RR<26)&dash;K[ring]=(.5+.5*((-(xx-159.5)-(yy-199.5))/36))[ring];K[(RR<23.3)&dash]=.02
met=np.stack([.02+.86*K*.92,.025+.86*K*.95,.045+.88*K*1.05],-1)+br[...,None]*(K>.06)[...,None];CK=FP.q(np.clip(met,0,1),.02);CK[K<0]=0
ls=(yy>=92)&(yy<124)&((xm==10)|(xm==11));CK[ls]=np.where((yy[ls]%5)<3,26,22);CK[(yy>=91)&(yy<125)&((xm==9)|(xm==12))]=1
dsc=RR<22.4;tl=np.clip(.10+.16*(1-RR/22),0,1);tq=FP.q(np.stack([tl*0,tl*1.0,tl*1.05],-1),.05);CK[dsc]=tq[dsc]
for r in(7.4,14.6,21.6): CK[np.abs(RR-r)<.55]=23
CK[dsc&((xx==160)|(yy==200))]=22;w=dsc&(np.abs(np.abs(xx-159.5)-(199.5-yy)*.80)<.7)&(yy<199);CK[w]=24
assert CK[100,160]==0;blob('cock_px',CK.tobytes());arr('u8','cock_w',[wv[y] if 16<=y<176 else 160 for y in range(224)]);save(np.where(CK[...,None]>0,FP.P[CK],(.3,.25,.4)),'cockpit.png',2)
# ------------------------------------------------ fonts: 0 clear, 1 outline, 2.. ink row
CH=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.!:/%>";EXT={'-':[8,8,8,8,8],'.':[0,96,96,0,0],'!':[0,95,95,0,0],':':[0,54,54,0,0],'/':[96,24,12,3,0],'%':[99,19,8,100,99],'>':[127,62,28,8,0]}
gl=lambda c:EXT[c] if c in EXT else S.glyph(c)
def small(c):
    q=np.zeros((8,8),int)
    for cx,b in enumerate(gl(c)):
        for y in range(7):
            if b>>y&1: q[y,cx+1]=2+y;q[y,min(7,cx+2)]=2+y
    k=q>0;s=np.zeros_like(k);s[1:,1:]|=k[:-1,:-1];s[1:]|=k[:-1];s[:,1:]|=k[:,:-1];q[s&~k]=1;return q
def big(c):
    q=np.zeros((16,16),int)
    for cx,b in enumerate(gl(c)):
        for y in range(7):
            if b>>y&1:
                for a in range(2): q[1+y*2+a,2+cx*2:2+cx*2+3]=2+(y*2+a)//2
    k=q>0;s=np.zeros_like(k)
    for a,b in((1,1),(1,0),(0,1),(1,2),(2,1)): s[a:,b:]|=k[:16-a,:16-b]
    s|=np.roll(k,-1,1);q[s&~k]=1;return q
blob('font_px',b''.join(small(c).astype(np.uint8).tobytes() for c in CH));blob('big_px',b''.join(big(c).astype(np.uint8).tobytes() for c in CH))
# ------------------------------------------------ small sprites
def cross():
    q=np.zeros((32,32),int)
    for s in range(4):
        t=np.zeros((16,16),int);t[1:3,1:8]=26;t[1:8,1:3]=26;t[3,3:8]=1;t[3:8,3]=1;t[15,10:14]=2;t[10:14,15]=2;q[(s>>1)*16:(s>>1)*16+16,(s&1)*16:(s&1)*16+16]=t[::-1 if s>>1 else 1,::-1 if s&1 else 1]
    return q
def arrow():
    q=np.zeros((16,16),int)
    for i in range(8): q[7-i:9+i,3+i]=36 if i<7 else 34
    for i in range(1,6): q[8-i:8+i,4+i]=[0,32,31,30,29,28][i]
    return q
MI=["...33...","...66...","..3443..","..3443..","..3443..","..3443..",".6.33.6.",".6.99.6."];HX={'.':0,'3':3,'4':4,'6':36,'9':30}
blob('cross_px',cross().astype(np.uint8).tobytes());blob('arrow_px',arrow().astype(np.uint8).tobytes());blob('micon_px',np.array([[HX[c] for c in r] for r in MI],np.uint8).tobytes());log('pictures')
