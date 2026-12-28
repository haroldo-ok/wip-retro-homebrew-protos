# turns rendered art + course definitions into ROM data: gen/*.bin, src/data.s, inc/data.h
import sys,os,struct,json,math,numpy as np
sys.path.insert(0,'tools');import course,sky
LV=np.array([0,36,73,109,146,182,219,255])
blobs=[];hdr=[]
def add(name,data,ctype,align=2):
    if isinstance(data,np.ndarray):data=data.tobytes()
    open(f'gen/{name}.bin','wb').write(bytes(data)+b'\0'*(-len(data)%2));blobs.append((name,align));hdr.append(f'extern const {ctype} {name}[];')
def be(fmt,vals):return struct.pack('>%d%s'%(len(vals),fmt),*vals)
def cram(c):return (c[2]<<9)|(c[1]<<5)|(c[0]<<1)
def q3(rgb):return tuple(int(v) for v in np.clip(np.round(np.asarray(rgb)*7),0,7).astype(int))
W3=np.array([.30,.59,.20])**.5
def lab(rgb):return np.asarray(rgb,float)*W3   # weighted distance space, rgb 0..1
def t4(px):px=px.reshape(-1,8,8);return ((px[:,:,0::2]<<4)|px[:,:,1::2]).astype(np.uint8)   # n,8,4
def kmeans(x,w,k,seed=0,it=25,fixed=None):
    r=np.random.RandomState(seed);f=0 if fixed is None else len(fixed)
    c=np.zeros((0,3)) if fixed is None else np.asarray(fixed,float)
    d=np.full(len(x),1e9) if not len(c) else ((x[:,None]-c[None])**2).sum(2).min(1)
    while len(c)<k:
        p=np.where(d>1e8,1,d)*w;i=int(np.argmax(p*(.7+.3*r.rand(len(p)))));c=np.vstack([c,x[i]]);d=np.minimum(d,((x-c[-1])**2).sum(1))
    for _ in range(it):
        a=((x[:,None]-c[None])**2).sum(2).argmin(1)
        for j in range(f,k):
            m=a==j
            if m.any():c[j]=np.average(x[m],axis=0,weights=w[m])
    return c
def uniqpal(cs):   # snap to 9-bit, no duplicates where avoidable
    out=[]
    for c in cs:
        q=q3(c)
        if q not in out:out.append(q)
    return out
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.
def dither(im,pal,amt):  # im h,w,3 (0..1), pal list of rgb01 -> index; picks between the two best colours by ordered dither
    h,w=im.shape[:2];P=np.asarray(pal);x=im.reshape(-1,3);d=((lab(x)[:,None]-lab(P)[None])**2).sum(2);a=d.argmin(1)
    if amt:
        e=x+(x-P[a])*1.0;d2=((lab(e)[:,None]-lab(P)[None])**2).sum(2);b=d2.argmin(1);v=P[b]-P[a];L=(v**2).sum(1)
        t=np.where(L>1e-9,((x-P[a])*v).sum(1)/np.maximum(L,1e-9),0);yy,xx=np.mgrid[:h,:w];th=BAY[yy%4,xx%4].reshape(-1);far=L>.13   # never mix colours that are far apart
        a=np.where((t*amt>th*.98+.02)&~far,b,a)
    return a.reshape(h,w)
class Tiles:
    def __init__(s,base):s.base=base;s.d={};s.t=[]
    def get(s,t):   # -> attribute bits (index + flips)
        for f in range(4):
            u=t[:,::-1] if f&1 else t;u=u[::-1] if f&2 else u
            i=s.d.get(u.tobytes())
            if i is not None:return i|(f&1)<<11|(f>>1)<<12
        i=s.base+len(s.t);s.d[t.tobytes()]=i;s.t.append(t.copy());return i
    def data(s):return t4(np.array(s.t,np.uint8)) if s.t else np.zeros(0,np.uint8)
def tiles_of(ix):h,w=ix.shape;return ix.reshape(h//8,8,w//8,8).transpose(0,2,1,3).reshape(-1,8,8)
def reduce_tiles(T,PL,pals,limit): # T: n,8,8 indices, PL: palette per tile. merge the closest tiles until the count fits
    RGB=np.array([pals[p][t] for p,t in zip(PL,T)]).reshape(len(T),-1).astype(np.float32)
    key={};uni=[];idx=[]
    for i in range(len(T)):
        k=None
        for f in range(4):
            u=T[i][:,::-1] if f&1 else T[i];u=u[::-1] if f&2 else u
            if (PL[i],u.tobytes()) in key:k=key[(PL[i],u.tobytes())];break
        if k is None:k=len(uni);key[(PL[i],T[i].tobytes())]=k;uni.append(i)
        idx.append(k)
    n=len(uni)
    if n<=limit:return T,PL,n
    cnt=np.bincount(idx,minlength=n).astype(float);A=RGB[uni];F=[A.reshape(n,8,8,3)];F+=[F[0][:,:,::-1],F[0][:,::-1],F[0][:,::-1,::-1]];F=[f.reshape(n,-1) for f in F]
    D=np.full((n,n),1e9,np.float32);FF=np.zeros((n,n),np.uint8)
    for k in range(4):
        d=(A**2).sum(1)[:,None]+(F[k]**2).sum(1)[None]-2*A@F[k].T;m=d<D;D[m]=d[m];FF[m]=k
    np.fill_diagonal(D,1e9);alive=np.ones(n,bool);rep={}
    cost=D*np.minimum(cnt[:,None],6)   # cost of replacing i by j
    while alive.sum()>limit:
        i,j=np.unravel_index(cost.argmin(),cost.shape);rep[i]=(j,FF[i,j]);cost[i,:]=1e12;cost[:,i]=1e12;alive[i]=False;cnt[j]+=cnt[i]
        cost[j]=np.where(cost[j]>1e10,cost[j],D[j]*min(cnt[j],6))
    T=T.copy();PL=PL.copy();T0=T.copy();P0=PL.copy()
    for i in range(len(T)):
        k=idx[i];f=0
        # flip between tile i and its unique representative
        for g in range(4):
            u=T0[uni[k]];u=u[:,::-1] if g&1 else u;u=u[::-1] if g&2 else u
            if (u==T0[i]).all():f=g;break
        hop=0
        while k in rep and hop<200:j,g=rep[k];f^=int(g);k=j;hop+=1
        u=T0[uni[k]];u=u[:,::-1] if f&1 else u;u=u[::-1] if f&2 else u;T[i]=u;PL[i]=P0[uni[k]]
    return T,PL,limit
# ------------------------------------------------------------------ sprites
CP=[(0,0,0),(0,0,0),(1,1,2),(3,3,3),(5,5,5),(7,7,7),(7,1,0),(4,0,0),(1,2,4),(0,7,5),(0,5,4),(0,3,3),(7,5,0),(5,3,0),(3,4,7),(1,1,4)]
add('pal_cars',be('H',[cram(c) for c in CP]),'u16')
carlut={}
for i in range(15,0,-1):r,g,b=CP[i];carlut[(r*36)<<16|(g*36)<<8|b*36]=i
raw=open('gen/sprites.bin','rb').read();o=0;recs=[]
while True:
    r=struct.unpack_from('<8i',raw,o);o+=32
    if r[0]<0:break
    recs.append((r,np.frombuffer(raw,np.uint32,r[4]*r[5],o).reshape(r[5],r[4])));o+=r[4]*r[5]*4
import re
names=re.findall(r'OB\(([A-Z_]+),',open('tools/types.h').read().split('vector<ObjT> objs')[1].replace('#define OB(n,',''));names=[n for n in names if n!='n']
ID={n:i for i,n in enumerate(names)}
tileblob=[];ntile=0;frames=bytearray();parts=bytearray();nf=0;npart=0
def cut(ix,ax,ay):   # index image -> list of hardware sprites (x,y,w,h in tiles)
    h,w=ix.shape;best=None
    for oy in range(0,8,2):
        for ox in range(0,8,2):
            H=(h+oy+7)//8;Wd=(w+ox+7)//8;p=np.zeros((H*8,Wd*8),np.uint8);p[oy:oy+h,ox:ox+w]=ix;m=(p.reshape(H,8,Wd,8)!=0).any((1,3));k=m.sum()+.15*(H*Wd-m.sum())
            if best is None or k<best[0]:best=(k,ox,oy,p,m)
    _,ox,oy,p,m=best;H,Wd=m.shape;left=m.copy();L=[]
    while left.any():
        bs=None;ys,xs=np.nonzero(left);y=ys[0];cx=xs[ys==y][0]
        for sh in range(4,0,-1):
            for sw in range(4,0,-1):
                for x0 in range(max(0,cx-sw+1),cx+1):
                    if x0+sw>Wd or y+sh>H:continue
                    c=left[y:y+sh,x0:x0+sw].sum();s=c-.8*(sh*sw-c)-1.2
                    if bs is None or s>bs[0]:bs=(s,x0,sw,sh)
        _,x0,sw,sh=bs;left[y:y+sh,x0:x0+sw]=False;L.append((x0,y,sw,sh))
    return p,ox,oy,L
TK={};CAT=['?']
def emit(ix,ax,ay):
    t_=ntile;r_=emit_(ix,ax,ay);TK[CAT[0]]=TK.get(CAT[0],0)+(ntile-t_)*32;return r_
def emit_(ix,ax,ay):
    global ntile,nf,npart,frames,parts
    p,ox,oy,L=cut(ix,ax,ay);t0=ntile;n=0;pp=[]
    for x,y,w,h in L:
        for c in range(w):tileblob.append(t4(p[y*8:(y+h)*8,(x+c)*8:(x+c+1)*8]))
        dx=x*8-ox-ax;dy=y*8-oy-ay;pp.append(struct.pack('>hHHhh',dy+128,((w-1)<<2|(h-1))<<8,n,dx+128,-(dx+w*8)+128));n+=w*h
    ntile+=n;bx=max(max(abs(x*8-ox-ax),abs(x*8-ox-ax+w*8)) for x,y,w,h in L);by=max(max(abs(y*8-oy-ay),abs(y*8-oy-ay+h*8)) for x,y,w,h in L);frames+=struct.pack('>IIHHhh',t0*32,npart*10,n*16,len(L),bx,by);parts+=b''.join(pp);npart+=len(L);nf+=1;return nf-1
def carix(a):
    u=np.unique(a);ix=np.zeros(a.shape,np.uint8)
    for v in u:
        if v>>24:ix[a==v]=carlut[int(v)&0xFFFFFF]
    return ix
import objects;sec,builds=objects.make()
frame_of={};hero=[];traf={};show=[]
for r,a in recs:
    CAT[0]='hero' if r[0]==0 else 'traffic' if r[0]==1 else 'show'
    if r[0]==1 and r[1]<6 and r[3]>8 and r[3]&1:continue
    if r[0]==0:hero.append(emit(carix(a),r[6],r[7]) if len(hero)%17<=8 else hero[len(hero)//17*17+16-len(hero)%17])   # turning right is turning left, mirrored
    elif r[0]==1:traf[(r[1],r[2],r[3])]=emit(carix(a),r[6],r[7])
    elif r[0]==3:show.append(emit(carix(a),r[6],r[7]))
NS=19
def fill(get): # scale row -> 19 frame ids; bigger than rendered reuses the biggest, smaller = none
    row=[get(k) for k in range(NS)]
    for k in range(1,NS-1):
        if row[k] is None and row[k-1] is not None and row[k+1] is not None:row[k]=row[k-1]
    first=next(k for k in range(NS) if row[k] is not None);return [row[first] if k<first else (65535 if row[k] is None else row[k]) for k in range(NS)]
trows=[]
for k in range(6):
    for v in range(2):trows+=fill(lambda q:traf.get((k,v,q)))
for m in range(3):trows+=fill(lambda q:traf.get((6+m,0,q)))
add('traf_frames',be('H',trows),'u16');add('hero_frames',be('H',hero),'u16');add('show_frames',be('H',show),'u16')
SMK=[];   # smoke puffs and boost flame for the road, drawn with car-palette greys
for rad,c in((3,4),(5,5),(7,4),(6,3)):
    n=16;yy,xx=np.mgrid[:n,:n]+.5;d=np.hypot(xx-8,yy-8)+.8*np.sin(np.arctan2(yy-8,xx-8)*5);ix=np.where(d<rad,c,0).astype(np.uint8);ix[(d<rad)&(((xx+yy).astype(int)&1)==0)&(d>rad*.45)]=0;SMK.append(emit(ix,8,8))
for q in range(2):
    ix=np.zeros((16,8),np.uint8)
    for y in range(16):
        w=max(0,(3.2 if q else 2.4)-abs(y-5)*(.35 if y>5 else .8));x=np.abs(np.arange(8)+.5-4);ix[y][x<w]=12;ix[y][x<w*.5]=5
    SMK.append(emit(ix,4,8))
for q in range(3):   # paper lanterns for the causeway ending
    w,h=((5,8),(8,12),(12,18))[q];n=24;yy,xx=np.mgrid[:n,:16]+.5;e=((xx-8)/(w/2))**2+((yy-12)/(h/2))**2;ix=np.zeros((n,16),np.uint8);ix[e<1]=12;ix[(e<1)&(((yy-12)*.6+(xx-8))>w*.12)]=13;ix[(e<.42)]=5;ix[(np.abs(yy-12-h/2)<.8+q*.4)&(np.abs(xx-8)<w*.28)]=6;ix[(np.abs(yy-12+h/2)<.8+q*.4)&(np.abs(xx-8)<w*.28)]=6;SMK.append(emit(ix,8,12))
for q in range(2):
    ix=np.zeros((8,8),np.uint8);ix[2:3+q,2:3+q]=5;SMK.append(emit(ix,2,2))
add('fx_frames',be('H',SMK),'u16')
add('sprite_tiles',np.concatenate([t.reshape(-1) for t in tileblob]),'u8',256)
add('sprite_frames',frames,'Frame');add('sprite_parts_b',parts,'u8');hdr.append(f'#define N_FRAMES {nf}')
hm=max(struct.unpack_from('>H',frames,i*16+8)[0]//16 for i in hero);print('hero max',hm);hdr.append(f'#define HERO_MAX {hm}');print({k:v//1024*1 for k,v in TK.items()});print('sprite tiles',ntile,ntile*32//1024,'KB frames',nf,'parts',npart,'max tiles',max(struct.unpack_from('>H',frames,i*16+8)[0]//16 for i in range(nf)))
# ------------------------------------------------------------------ skylines (palette 1 is all theirs) and terrain colours
from tpal import tpal
SKYT=904;st=[];allp=[]
for i,s in enumerate(sec):
    b=builds[i];im=sky.paint(s['sky']);x=im.reshape(-1,3);q,c=np.unique((x*63).round().astype(int),axis=0,return_counts=True);P=[]
    cc=kmeans(lab(q/63.),c.astype(float)**.55,22,i,40)/W3
    for z in cc:
        k=q3(np.clip(z,0,1))
        if k not in P and len(P)<15:P.append(k)
    P=(P+[(0,0,0)]*15)[:15];ix=(dither(im,np.array(P)/7.,1)+1).astype(np.uint8);G=Tiles(SKYT);pl=np.vstack([[0,0,0],np.array(P)/7.])
    T,PL,nn=reduce_tiles(tiles_of(ix),np.zeros(22*64,int),[pl],250);sm=[G.get(t)|1<<13 for t in T];add(f'smap{i}',be('H',sm),'u16');add(f'gtiles{i}',G.data(),'u8',32)
    allp+=[cram(c) for c in tpal(i)]+[0]+[cram(c) for c in P]+[cram(tuple(c)) for c in np.frombuffer(open(f'gen/opal{i}.bin','rb').read(),np.uint8).reshape(16,3).tolist()];st.append((0,len(G.t)));print(s['name'],'sky tiles',len(G.t),'models',len(b['obs']))
add('stage_pal',be('H',allp),'u16')
# ------------------------------------------------------------------ course tables
Q=1<<23
def w32(v):return struct.pack('>I',int(round(v*Q))&0xFFFFFFFF)
info=[];clip=[list(map(int,l.split())) for l in open('gen/clipb.txt')]
for i,b in enumerate(builds):
    add(f'cx{i}',b''.join(w32(v) for v in b['X']),'u32',4);add(f'cy{i}',b''.join(w32(v) for v in b['Y']),'u32',4)
    pr=[0]*b['n']
    add(f'cn{i}',b''.join(struct.pack('>bbBB',max(-127,min(127,round(k*4000))),round(g*1000),z,0) for k,g,z in zip(b['K'],b['G'],pr)),'NodeK')
    vz=np.fromfile(f'gen/v{i}.bin','<u4');add(f'seen{i}',be('H',(vz&65535).tolist()),'u16')
    info.append(f'{{"{sec[i]["name"]}",{b["M"]},{b["n"]},{int(b["fork"])},{st[i][1]},cx{i},cy{i},cn{i},seen{i},smap{i},gtiles{i},{clip[i][0]},{{{clip[i][2]},{clip[i][1]},{clip[i][3]}}}}}')
add('fork_sepx',b''.join(struct.pack('>h',v) for v in [0]*140+[round(v*128) for v in builds[0]['sep'][:150]]),'s16');add('fork_sep',b''.join(struct.pack('>h',round(v*128)) for v in builds[0]['sep'][:150]),'s16');add('fork_k',b''.join(struct.pack('>b',round(v*4000)) for v in builds[0]['bk'][:150]),'s8')
# perspective: 212/z in Q8.  z in nodes: 1/256 steps below 16 nodes, 1/16 beyond
add('persp',be('H',[min(32767,round(212/(2.2*max(z,1)/256)*256)) for z in range(4096)]),'u16');add('persp_far',be('H',[min(32767,round(212/(2.2*max(z,1)/16)*256)) for z in range(130*16)]),'u16')
# terrain patterns: byte -> 8 pixels mask, and four XOR masks per colour set (first word of the kind table: 1 or 2 bits a pixel)
add('mask8',be('I',[sum((15 if v>>(7-x)&1 else 0)<<(28-4*x) for x in range(8)) for v in range(256)]),'u32',4)
cs=[[] for _ in range(8)]
for l in open('gen/combos.txt'):s_,k_=map(int,l.split());cs[s_].append(k_)
R=lambda c:c*0x11111111
tb=b'';kd=b''
for q in cs:
    assert len(q)<=256
    for k in q+[0]*(256-len(q)):
        pl=k>>17<<7
        if k&0x10000:c=[k>>12&15,k>>8&15,k>>4&15,k&15];tb+=be('I',[R(c[0]),R(c[0]^c[1]),R(c[0]^c[2]),R(c[0]^c[1]^c[2]^c[3])]);kd+=bytes([2|pl])
        else:c=[k>>4&15,k&15];tb+=be('I',[R(c[0]),R(c[0]^c[1]),0,0]);kd+=bytes([1|pl])
add('sets',tb,'u32',4);add('kinds',kd,'u8');add('huff',open('gen/huff.bin','rb').read(),'u8')
# scale index from perspective value (P>>4)
sc=[]
for p in range(2048):
    ppm=p*16/256.;k=99 if ppm<.6 else round(4*math.log2(36/max(ppm,.01)));sc.append(0 if k<0 else 255 if k>18 else k)
add('scale_of',bytes(sc),'u8')
add('sintab',b''.join(struct.pack('>h',round(256*math.sin(i*math.pi/128))) for i in range(256)),'s16')
# ------------------------------------------------------------------ fonts
GJ=json.load(open('orig/font.json'));CH=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!/-.:'";GJ['.']=[0,0,0,0,0,4,4];GJ[':']=[0,4,4,0,4,4,0];GJ["'"]=[4,4,8,0,0,0,0]
def g57(c):return np.array([[GJ[c][y]>>(4-x)&1 for x in range(5)] for y in range(7)],np.uint8) if c!=' ' else np.zeros((7,5),np.uint8)
def small(c,col,bg):
    g=g57(c);o=np.full((8,8),bg,np.uint8);b=np.zeros((9,10),np.uint8)
    for y in range(7):
        for x in range(5):
            if g[y,x]:b[y,x:x+2]=1
    sh=np.zeros((9,10),np.uint8);sh[1:,1:]=b[:-1,:-1]
    o[sh[:8,:8]>0]=1;o[b[:8,:8]>0]=col;return o
def tall(c):
    g=g57(c);G=np.kron(g,np.ones((2,1),np.uint8));o=np.zeros((16,8),np.uint8);ft=[5,5,5,5,12,12,12,12,12,13,13,13,13,13]
    b=np.zeros((16,9),np.uint8);
    for y in range(14):
        for x in range(5):
            if G[y,x]:b[y,x+0:x+2]=1
    sh=np.zeros((17,10),np.uint8);sh[1:17,1:10]=b;sh[2:17,1:10]|=b[:15]
    o[sh[:16,:8]>0]=1
    for y in range(14):o[y][b[y,:8]>0]=ft[y]
    return o
def digit(c):   # 16x24 clock digits with a bevel
    g=g57(c);G=np.kron(g,np.ones((3,3),np.uint8))[:21,:15];o=np.zeros((24,16),np.uint8);p=np.zeros((26,20),np.uint8);p[1:22,1:16]=G
    for y in range(21):
        for x in range(13):
            pass
    k=np.zeros((24,16),np.uint8)
    for y in range(24):
        for x in range(16):
            yy,xx=y,x*15//14
            a=G[yy,xx] if yy<21 and xx<15 else 0;s=G[yy-2,xx-2] if 2<=yy<23 and 2<=xx<17 and xx-2<15 else 0
            k[y,x]=(5 if yy<8 else 12 if yy<15 else 13) if a else 1 if s else 0
    return k
fs=[]
for col,bg in((5,0),(12,0),(5,2),(12,2),(9,2)):fs+=[small(c,col,bg) for c in CH]
add('font_small',t4(np.array(fs)),'u8',32)
tl=[]
for c in CH:t=tall(c);tl+=[t[:8],t[8:]]
add('font_tall',t4(np.array(tl)),'u8',32)
dg=[]
for c in '0123456789':
    t=digit(c)
    for y in range(3):
        for x in range(2):dg.append(t[y*8:y*8+8,x*8:x*8+8])
# HUD bits: rev bar cells (0..4 lit columns of 2 px), gear box, panel tiles, route dots
for n in range(5):
    for hi in range(3):
        o=np.full((8,8),2,np.uint8)
        for q in range(4):
            if q<n:o[1:7,q*2]=(9,12,6)[hi]
        dg.append(o)
pan=np.full((8,8),2,np.uint8);dg.append(pan)
e=pan.copy();e[0]=12;e[1]=1;dg.append(e);e=pan.copy();e[:,0]=12;e[:,1]=1;dg.append(e);e=pan.copy();e[0]=12;e[:,0]=12;e[1,1:]=1;e[1:,1]=1;dg.append(e)
o=np.zeros((8,8),np.uint8);o[2:6,1:7]=1;o[3:5,2:6]=4;dg.append(o);o=o.copy();o[3:5,2:6]=6;dg.append(o);o=np.zeros((8,8),np.uint8);o[1:7,2:6]=1;o[2:6,3:5]=12;dg.append(o)   # route dots: off, passed, here
o=pan.copy()
for y in range(7):o[y,1:1+max(0,4-abs(y-3))+1]=12
dg.append(o)   # menu arrow
add('font_hud',t4(np.array(dg)),'u8',32);hdr+=[f'#define N_CH {len(CH)}',f'#define N_HUDT {len(dg)}']
open('gen/ch.txt','w').write(CH);mp=[0]*128
for i,c in enumerate(CH):mp[ord(c)]=i
add('char_ix',bytes(mp),'u8')
# ------------------------------------------------------------------ pictures
def load(n,w,h):a=np.fromfile(f'gen/{n}.raw',np.uint32).reshape(h,w);return a
def picture(name,n,limit,base,npal=3,amt=.9,keep=None):
    a=load(n,320,224);im=np.stack([a>>16&255,a>>8&255,a&255],-1)/255.;tl=im.reshape(28,8,40,8,3).transpose(0,2,1,3,4).reshape(-1,64,3)
    # tile clustering into palettes
    m=np.concatenate([tl.mean(1),tl.std(1)*.7],1);r=kmeans(np.concatenate([lab(tl.mean(1)),tl.std(1)*.4],1)[:,:3],np.ones(len(tl)),npal,1,30);g=((lab(tl.mean(1))[:,None]-r[None])**2).sum(2).argmin(1);P=[None]*npal
    for it in range(10):
        E=[]
        for p in range(npal):
            x=tl[g==p].reshape(-1,3)
            if len(x)==0:x=tl.reshape(-1,3)[::97]
            q,c=np.unique((x*31).round().astype(int),axis=0,return_counts=True);cc=np.clip(kmeans(lab(q/31.),c.astype(float)**.7,15,it*0+p,14)/W3,0,1);u=uniqpal(cc);P[p]=(u+[u[0]]*15)[:15]
            E.append(((lab(tl)[:,:,None]-lab(np.array(P[p])/7.)[None,None])**2).sum(3).min(2).sum(1))
        ng=np.array(E).argmin(0)
        if (ng==g).mean()>.995:break
        g=ng
    T=np.zeros((1120,8,8),np.uint8);
    for p in range(npal):
        d=tiles_of((dither(im,np.array(P[p])/7.,amt)+1).astype(np.uint8));T[g==p]=d[g==p]
    pals=[np.vstack([[0,0,0],np.array(q)/7.]) for q in P];T,g,k=reduce_tiles(T,g,pals,limit);X=Tiles(base);mp=[X.get(t)|int(p)<<13 for t,p in zip(T,g)]
    add(name+'_tiles',X.data(),'u8',32);add(name+'_map',be('H',mp),'u16');add(name+'_pal',be('H',[cram(c) for q in P for c in [(0,0,0)]+q]),'u16');hdr.append(f'#define N_{name.upper()} {len(X.t)}');print(name,'tiles',len(X.t))
    prev=np.array([pals[p][t] for p,t in zip(g,T)]).reshape(28,40,8,8,3).transpose(0,2,1,3,4).reshape(224,320,3);from PIL import Image;Image.fromarray((prev*255).astype(np.uint8)).save(f'gen/prev_{name}.png')
picture('title','title_bg',760,PB:=512)
picture('enda','endA',890,PB);picture('endb','endB',890,PB);picture('rmap','map',560,PB)
def layer(name,n,w,h,base):
    ix=carix(load(n,w,h));X=Tiles(base);X.get(np.zeros((8,8),np.uint8));mp=[X.get(t)|3<<13 for t in tiles_of(ix)];add(name+'_tiles',X.data(),'u8',32);add(name+'_map',be('H',mp),'u16');hdr.append(f'#define N_{name.upper()} {len(X.t)}');print(name,'tiles',len(X.t))
layer('tcar','title_car',320,224,1);layer('tlogo','logo',256,72,1)
add('map_xy',bytes(int(v) if int(v)<256 else 255 for v in open('gen/map.inc').read().strip(',').split(',')),'u8')
mx=[int(v) for v in open('gen/map.inc').read().strip(',').split(',')];add('map_pos',b''.join(struct.pack('>h',v) for v in mx),'s16')
# ------------------------------------------------------------------ the terrain stream goes last, above the 2 MB line that save RAM shares
for n in('pat1','stream'):add(n,open(f'gen/{n}.bin','rb').read(),'u8',4)
# ------------------------------------------------------------------ source files
with open('src/data.s','w') as f:
    f.write('    .section .rodata_bin,"a"\n')
    for n,a in blobs:
        if n in('pat1','pat2','stream'):continue
        f.write(f'    .align {max(a,2)}\n    .globl {n}\n{n}:\n    .incbin "gen/{n}.bin"\n')
with open('inc/data.h','w') as f:
    f.write('#ifndef DATA_H\n#define DATA_H\n#include <genesis.h>\ntypedef struct{u32 tiles;u32 part;u16 words;u16 n;s16 bx,by;}Frame;\ntypedef struct{s16 dy;u16 size,tile;s16 dx,fx;}Part;\ntypedef struct{s8 k,g;u8 prof,pad;}NodeK;\n')
    f.write('typedef struct{const char*name;u16 M,n,fork,ntile;const u32*x,*y;const NodeK*k;const u16*seen;const u16*smap;const u8*gtiles;u16 trunk;u32 clip[3];}Stage;\n'+'\n'.join(hdr)+'\n#define PBASE 512\n#define TBASE 256\n')
    f.write('#ifdef STAGE_DEF\nconst Stage stages[8]={\n'+',\n'.join(info)+'};\n#else\nextern const Stage stages[8];\n#endif\n')
    f.write('#endif\n')
print('total KB',sum(os.path.getsize(f'gen/{n}.bin') for n,_ in blobs)//1024)
