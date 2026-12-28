"""Renders every picture from polygon models and converts it to Mega Drive tiles, palettes and tables."""
import sys,os,time;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from geo import *;import models_md as M;import scenes_md as S
from PIL import Image
T0=time.time();log=lambda *a:print('%5.0fs'%(time.time()-T0),*a,flush=True)
FO=1280/(2*np.pi)
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.-.47
YC=np.array([[.36,.56,.2],[.95,-.75,-.2],[-.25,-.55,.8]])*np.array([[1.5],[.95],[.75]])
TO=lambda c:np.asarray(c)@YC.T
ALL=np.array([[r,g,b] for b in range(8) for g in range(8) for r in range(8)])/7.
vdp=lambda c:(int(round(c[2]*7))<<9)|(int(round(c[1]*7))<<5)|(int(round(c[0]*7))<<1)
def pick(px,n,must=(),pw=.5):
    k,cnt=np.unique((np.clip(px,0,1)*23.99).astype(int),axis=0,return_counts=True);px=(k+.5)/24;w=cnt**pw
    D=((TO(px)[:,None]-TO(ALL)[None])**2).sum(2)*w[:,None];sel=[int(np.argmin(((ALL-np.array(m))**2).sum(1))) for m in must];fix=len(sel)
    cur=D[:,sel].min(1) if sel else np.full(len(px),9.)
    while len(sel)<n: sel.append(int(np.minimum(cur[:,None],D).sum(0).argmin()));cur=np.minimum(cur,D[:,sel[-1]])
    for _ in range(4):
        for i in range(fix,n):
            o=sel[:i]+sel[i+1:];cur=D[:,o].min(1);sel[i]=int(np.minimum(cur[:,None],D).sum(0).argmin())
    return ALL[sorted(set(sel),key=lambda j:ALL[j].sum())]
def quant(im,pal,amp,idx):
    h,w=im.shape[:2];b=np.tile(BAY,(h//4+1,w//4+1))[:h,:w];x=TO(np.clip(im+b[...,None]*amp,0,1)).astype(np.float32);P=TO(np.array(pal)).astype(np.float32)
    best=np.full((h,w),1e9,np.float32);o=np.zeros((h,w),np.uint8)
    for i,p in zip(idx,P):
        d=((x-p)**2).sum(2);m=d<best;best[m]=d[m];o[m]=i
    return o
def tiles(q):            # -> rows,cols,32
    h,w=q.shape;q=q.reshape(h//8,8,w//8,8).transpose(0,2,1,3).astype(np.uint8);return (q[...,0::2]<<4|q[...,1::2]).reshape(h//8,w//8,32)
C=[];H=[];BINS={'gfx':bytearray(),'ground':bytearray(),'pano':bytearray(),'pics':bytearray()}
def put(bn,b):
    b=bytes(b);k=BINS[bn];o=len(k);k.extend(b);return o
def arr(ty,name,v,per=24):
    v=[int(x) for x in v];C.append(f"const {ty} {name}[{len(v)}]={{\n"+"\n".join(",".join(map(str,v[i:i+per]))+"," for i in range(0,len(v),per))+"};");H.append(f"extern const {ty} {name}[{len(v)}];")
os.makedirs('shots',exist_ok=True);os.makedirs('res',exist_ok=True)
# ---------- palettes: PAL2 machines, fire and cockpit; PAL3 obstacles (per sector)
VP=[(0,0,0),(0,0,0),(1,1,2),(2,2,3),(4,4,4),(5,5,6),(7,7,7),(3,0,0),(6,1,0),(7,3,0),(7,5,1),(7,7,3),(0,2,2),(0,4,4),(2,7,7),(4,2,1)]
vidx=list(range(1,16));vpal=[np.array(VP[i])/7. for i in vidx];arr('u16','pal_veh',[vdp(np.array(c)/7.) for c in VP])
import pickle
NS=16;PXM=[34/1.18**i for i in range(NS)];DIST=[FO/p for p in PXM]
def save(a,n,z=2): Image.fromarray((np.clip(a,0,1)*255).astype(np.uint8)).resize((a.shape[1]*z,a.shape[0]*z),0).save('shots/'+n)
def sec_sprites():
    # ---------- sprite frames
    NS=16;PXM=[34/1.18**i for i in range(NS)];DIST=[FO/p for p in PXM]
    global fr,parts
    fr=[];parts=[];CAND=[(w,h) for w in range(4,0,-1) for h in range(4,0,-1)]
    def cover(q,ox,oy):
        "split into hardware sprites; returns tiles + parts relative to the anchor"
        ys,xs=np.where(q>0)
        if len(ys)==0: q=q.copy();q[oy-1,ox]=1;ys,xs=np.where(q>0)
        y0,y1,x0,x1=ys.min(),ys.max()+1,xs.min(),xs.max()+1;H8=(y1-y0+7)//8;W8=(x1-x0+7)//8
        best=None
        for sx in range(0,8,3):
            g=np.zeros((H8*8+8,W8*8+8),np.uint8);sub=q[y0:y1,x0:x1];g[:y1-y0,sx:sx+x1-x0]=sub;g=g[:H8*8];t=tiles(g);o=t.any(2)
            if best is None or o.sum()<best[0]: best=(o.sum(),t,o,sx)
        _,t,o,sx=best;R,Cc=o.shape;left=o.copy();ps=[];dat=bytearray();n=0
        while left.any():
            y=int(np.argmax(left.any(1)));x=int(np.argmax(left[y]));bs=None
            for w,h in CAND:
                for dx in range(w):
                    X=x-dx
                    if X<0 or X+w>Cc or y+h>R: continue
                    c=left[y:y+h,X:X+w].sum();sc=c-(w*h-c)*.75-1.6
                    if bs is None or sc>bs[0]: bs=(sc,X,w,h)
            _,X,w,h=bs;left[y:y+h,X:X+w]=False
            ps.append((x0-sx+X*8-ox,y0+y*8-oy,((w-1)<<2)|(h-1),n))
            for c in range(w):
                for r in range(h): dat+=t[y+r,X+c].tobytes()
            n+=w*h
        return dat,ps,n
    def addframe(q,ox,oy):
        dat,ps,n=cover(q,ox,oy);assert n<256 and all(-128<=p[0]<128 and -128<=p[1]<128 for p in ps),(n,ps)
        fr.append((put('gfx',dat),n,len(ps),len(parts)//4))
        for p in ps: parts.extend((p[0]&255,p[1]&255,p[2],p[3]))
    def frame(mod,yaw,s,wm,hm,pal,idx,sun,tint=None,shw=0,amp=.075,keep=False,floor=0):
        d=DIST[s];p=PXM[s];w=int(np.ceil(wm*p/16)*16);h=int(np.ceil(hm*p/8)*8+8);base=int(round(FO/d));fl=int(floor*p)+3
        m=Mesh();m.add(mod,(0,d,0),yaw)
        if tint: m.c=[((c[0]*tint[0],c[1]*tint[1],c[2]*tint[2],c[3]) if abs(c[0]-c[1])<.01 and abs(c[1]-c[2])<.01 else c) for c in m.c]
        o=render(m,cyl(-w//2,base-h+fl,w,h,4,FO),(0,0,1),16,sun=sun,suncol=(1.0,.98,.95),amb=(.40,.40,.46))
        a=o[...,3];rgb=o[...,:3]/np.maximum(a[...,None],1e-4);q=quant(rgb,pal,amp,idx);q[a<(.45 if s<11 else .32)]=0
        if shw:      # stippled contact shadow
            yy,xx=np.mgrid[0:h,0:w];ry=max(1.2,shw*FO/d/d*.8);e=((xx+.5-w/2)/(shw*p))**2+((yy+.5-(h-fl))/ry)**2;q[(q==0)&(e<1)&((xx+yy)%2==0)]=1
        addframe(q,w//2,h-fl);return q
    SUN=(-.45,-.62,.7);sheet=[];mb=[]
    NY=[24,24,24,24,16];bank=[]
    for i,(mod,wm,hm,sh) in enumerate([(M.scarab(),3.2,1.7,1.25),(M.lancer(),3.4,2.0,.9),(M.bastion(),3.4,2.3,1.35),(M.moth(),3.4,1.9,.6),(M.courier(),3.2,2.1,.7)]):
        mb.append(len(fr));row=[]
        for k in range(NY[i]):
            for s in range(NS):
                q=frame(mod,k*2*np.pi/NY[i],s,wm,hm,vpal,vidx,SUN,shw=sh)
                if s==0 and k%4==0: row.append(q)
        sheet.append(np.concatenate(row[:4],1))
    log('machines',len(fr),len(BINS['gfx'])//1024,'KB')
    BS=5                      # bosses start at size 5 (14.9 px/m)
    for mod,wm,hm in((M.warden(),7.4,5.6),(M.oculus(),6.6,5.6)):
        mb.append(len(fr));row=[]
        for k in range(16):
            for s in range(BS,NS):
                q=frame(mod,k*np.pi/8,s,wm,hm,vpal,vidx,SUN,shw=2.2)
                if s==BS and k%4==0: row.append(q)
        sheet.append(np.concatenate(row,1))
    log('bosses',len(fr),len(BINS['gfx'])//1024,'KB')
    NB=12;mb.append(len(fr));row=[]
    for f in range(NB):
        for s in range(NS):
            q=frame(M.boom2(f,NB),0,s,3.7,3.4,vpal,vidx,SUN,floor=.35)
            if s==0 and f%3==1: row.append(q)
    sheet.append(np.concatenate(row,1))
    mb.append(len(fr))
    for k in range(8):
        for s in range(0,NS): frame(M.missile(),k*np.pi/4,s,2.6,1.4,vpal,vidx,SUN)
    log('explosions, missiles',len(fr),len(BINS['gfx'])//1024,'KB')
    obp=[];osheet=[];mb.append(len(fr))
    for l,(a,b) in enumerate(M.OBST):
        v=S.LV[l];mods=(a(),b());sm=[]
        for o in mods:
            m=Mesh();m.add(o,(0,6,0),.35);m.c=[((c[0]*v['tint'][0],c[1]*v['tint'][1],c[2]*v['tint'][2],c[3]) if abs(c[0]-c[1])<.01 and abs(c[1]-c[2])<.01 else c) for c in m.c]
            r=render(m,cyl(-52,-64,104,104,4,FO),(0,0,1),16,sun=v['sun'],suncol=(1,.98,.95),amb=(.4,.4,.46));k=r[...,3]>.6;sm.append((r[...,:3]/np.maximum(r[...,3:],1e-3))[k])
        pal=pick(np.concatenate(sm),15,must=((0,0,0),(1,.95,.45)));ix=list(range(1,1+len(pal)));obp+=[0]+[vdp(c) for c in pal]+[0]*(15-len(pal));r=[]
        for o in mods:
            for s in range(NS):
                q=frame(o,.35,s,2.7,3.0,pal,ix,v['sun'],v['tint'],shw=.95)
                if s==0: r.append(q)
        P=np.concatenate([[[.3,.3,.35]],pal,np.zeros((15-len(pal),3))]);osheet.append(np.concatenate([P[x] for x in r],1))
    arr('u16','pal_obs',obp)
    arr('u16','m_base',mb);H.append('typedef struct{u32 off;u8 n,np;u16 part;} Frame;');C.append('const Frame frames_[%d]={\n'%len(fr)+"\n".join(','.join('{%d,%d,%d,%d}'%f for f in fr[i:i+12])+',' for i in range(0,len(fr),12))+'};');H.append('extern const Frame frames_[%d];'%len(fr));H.append(f'#define NSIZE {NS}\n#define BSIZE0 {BS}\n#define NBOOM {NB}')
    arr('u8','fparts',parts,40)
    log('obstacles',len(fr),len(BINS['gfx'])//1024,'KB','max tiles',max(f[1] for f in fr),'max parts',max(f[2] for f in fr))
    W=max(x.shape[1] for x in sheet);V=np.array(VP)/7.;V[0]=(.3,.3,.35)
    def pad(x,W,v=0): return np.pad(x,[(0,0),(0,W-x.shape[1])]+[(0,0)]*(x.ndim-2),constant_values=v)
    save(V[np.concatenate([pad(x,W) for x in sheet])],'sprites.png');W2=max(x.shape[1] for x in osheet);save(np.concatenate([pad(x,W2,.3) for x in osheet]),'obstacles.png')

def sec_arenas():
    # ---------- arenas
    p0=[];p1=[];prev=[];rng=np.random.RandomState(9)
    def cloudn(w,h,seed,y0,y1,n):
        "thin wind-drawn streaks that repeat every w pixels"
        R=np.random.RandomState(seed);o=np.zeros((h,w));yy,xx=np.mgrid[0:h,0:w]
        for _ in range(n):
            x,y,L=R.uniform(0,w),R.uniform(y0,y1),R.uniform(12,34)
            for k in range(4):
                a,b_,q=x+R.uniform(-.7,.7)*L,y+R.uniform(-2.2,2.2),L*R.uniform(.45,1);dx=(xx-a+w/2)%w-w/2;o=np.maximum(o,np.exp(-(dx/q)**2-((yy-b_)/R.uniform(1.1,2.3))**2)*R.uniform(.5,1))
        return o
    for l,v in enumerate(S.LV):
        top,hor=np.array(v['top']),np.array(v['hor']);sky=lambda y:top+(hor-top)*(np.clip(np.asarray(y,float)/110.,0,1)**1.3)[...,None]
        o=render(S.pano(l),cyl(0,-80,1280,80,4,FO),(0,0,0),16,sun=v['sun'],suncol=v['sc'],amb=v['am'],fog=hor,fogd=600)
        full=np.repeat(sky(np.arange(112))[:,None],1280,1)
        n,col,k0={0:(7,(1,.5,.35),.6),1:(6,(1,1,1),.75),2:(8,(.5,.5,.25),.55),3:(5,(1,.95,.88),.7),4:(4,(.3,.3,.6),.4),5:(8,(.75,.12,.15),.6)}[l]
        k=np.tile(cloudn(128,112,l+3,30,92,n),(1,10))[...,None]*k0;full=full*(1-k)+np.array(col)*k
        if l in(0,4,5):
            R=np.random.RandomState(l)
            for _ in range(26 if l==4 else 16):
                x,y,b=R.randint(0,128),R.randint(0,70 if l==4 else 50),R.uniform(.35,1);full[y,x::128]=np.maximum(full[y,x::128],b*np.array((1,.95,.9) if l!=4 else (.85,.95,1)))
        skyim=full[:32,:128].copy();pim=full[32:]*(1-o[...,3:])+o[...,:3]
        gi=[]
        for ph in range(S.NPH):
            r=render(S.ground(l,ph),cyl(0,0,128,72,4,FO),(0,0,1),16,sun=v['sun'],suncol=v['sc'],amb=v['am'],fog=hor,fogd=95);gi.append(r[...,:3]+(1-r[...,3:])*hor)
        pal=pick(np.concatenate([pim.reshape(-1,3),np.repeat(skyim.reshape(-1,3),6,0)]),15);ix=list(range(1,1+len(pal)))
        gpal=pick(np.concatenate([gi[i].reshape(-1,3) for i in(0,16,32)]),15);gx=list(range(1,1+len(gpal)))
        p0+=[0]+[vdp(c) for c in pal]+[0]*(15-len(pal));p1+=[0]+[vdp(c) for c in gpal]+[0]*(15-len(gpal))
        pq=quant(pim,pal,.11,ix);sq=quant(skyim,pal,.11,ix);assert len(BINS['pano'])==l*(1600+64)*32
        put('pano',tiles(pq).transpose(1,0,2).tobytes());put('pano',tiles(sq).tobytes())      # 160 columns of 10 tiles, then sky 4x16
        for g in gi: q=quant(g,gpal,.07,gx);put('ground',tiles(q).tobytes())
        P=np.concatenate([[[0,0,0]],pal]);G=np.concatenate([[[0,0,0]],gpal]);prev.append(np.concatenate([np.tile(P[sq],(1,10,1)),P[pq],np.tile(G[quant(gi[0],gpal,.07,gx)],(1,10,1))]));log('arena',l)
    arr('u16','pal_pano',p0);arr('u16','pal_gnd',p1);save(np.concatenate(prev),'arenas.png',1)
    C.append("const char* const lv_name[6]={"+",".join('"%s"'%v['n'] for v in S.LV)+"};");H.append("extern const char* const lv_name[6];")

def stage(name,fn):      # each stage is cached; set FRESH=1 (or delete .cache) to render everything again
    global C,H
    f='.cache/'+name+'.pkl';os.makedirs('.cache',exist_ok=True)
    if os.path.exists(f) and not os.environ.get('FRESH'): c,h,b=pickle.load(open(f,'rb'))
    else:
        c0,h0,b0=len(C),len(H),{k:len(v) for k,v in BINS.items()};fn();c,h,b=C[c0:],H[h0:],{k:bytes(v[b0[k]:]) for k,v in BINS.items()};pickle.dump((c,h,b),open(f,'wb'));del C[c0:],H[h0:]
        for k in BINS: del BINS[k][b0[k]:]
    C+=c;H+=h
    for k in b: BINS[k].extend(b[k])
stage('sprites',sec_sprites);stage('arenas',sec_arenas)
# ---------- pictures: background plane (palettes 0/1) + optional logo plane (palette 2)
def reduce_tiles(q,maxt):
    R_,C_=q.shape[0]//8,q.shape[1]//8;T=q.reshape(R_,8,C_,8).transpose(0,2,1,3).reshape(-1,8,8);uniq=[];mp=[];key={}
    for t in T:
        for f,g in((0,t),(1,t[:,::-1]),(2,t[::-1]),(3,t[::-1,::-1])):
            if g.tobytes() in key: mp.append((key[g.tobytes()],f));break
        else: key[t.tobytes()]=len(uniq);uniq.append(t);mp.append((len(uniq)-1,0))
    return uniq,mp
def bgpicture(im,name,maxt):
    "30 colours: every tile picks the better of two palettes; near-identical tiles are merged down to maxt"
    h,w=im.shape[:2];R_,C_=h//8,w//8;T=im.reshape(R_,8,C_,8,3).transpose(0,2,1,3,4).reshape(-1,64,3);mean=T.mean(1);mm=TO(mean);c=mm[[mm[:,0].argmin(),mm[:,0].argmax()]].copy();lab=None
    for _ in range(12):
        lab=((mm[:,None]-c[None])**2).sum(2).argmin(1);c=np.stack([mm[lab==k].mean(0) if (lab==k).any() else c[k] for k in(0,1)])
    for it in range(3):
        pals=[pick(T[lab==k].reshape(-1,3),15,must=((0,0,0),)) for k in(0,1)]
        e=np.stack([((TO(T)[:,:,None]-TO(p)[None,None])**2).sum(3).min(2).sum(1) for p in pals],1);lab=e.argmin(1)
    qs=[quant(im,p,.09,list(range(1,1+len(p)))) for p in pals];L2=np.repeat(np.repeat(lab.reshape(R_,C_),8,0),8,1);q=np.where(L2==0,qs[0],qs[1])
    uniq,mp=reduce_tiles(q,maxt);PP=np.stack([np.concatenate([[[0,0,0]],p,np.zeros((15-len(p),3))]) for p in pals]);owner={}
    for (t,f),k in zip(mp,lab): owner.setdefault(t,k)
    I=np.stack([PP[owner[i]][u] for i,u in enumerate(uniq)]);B=(I+np.roll(I,1,1)+np.roll(I,1,2)+np.roll(np.roll(I,1,1),1,2)).reshape(len(uniq),-1).astype(np.float32)/4
    D=(B**2).sum(1)[:,None]+(B**2).sum(1)[None]-2*B@B.T;ow=np.array([owner[i] for i in range(len(uniq))]);D[ow[:,None]!=ow[None]]=1e9;np.fill_diagonal(D,1e9)
    to=np.arange(len(uniq));alive=np.ones(len(uniq),bool);use=np.bincount([m[0] for m in mp],minlength=len(uniq)).astype(float)
    while alive.sum()>maxt:
        j=np.unravel_index((D*use[:,None]).argmin(),D.shape);i,j=j;to[to==i]=j;use[j]+=use[i];alive[i]=False;D[i]=1e9;D[:,i]=1e9
    new={int(i):n for n,i in enumerate(np.where(alive)[0])};ts=np.array([uniq[i] for i in np.where(alive)[0]])
    mw=[((new[int(to[t])]+1)|(f&1)<<11|(f>>1)<<12|int(k)<<13) for (t,f),k in zip(mp,lab)]
    a=put('pics',tiles(ts.reshape(-1,8)).tobytes());b=put('pics',np.array(mw,'>u2').tobytes());arr('u32',name+'_ref',[a,len(ts),b,C_,R_]);arr('u16',name+'_pal',[vdp(c) for p in PP for c in p])
    out=np.array([PP[int(k)][ts[new[int(to[t])]][::(-1 if f&2 else 1),::(-1 if f&1 else 1)]] for (t,f),k in zip(mp,lab)]).reshape(R_,C_,8,8,3).transpose(0,2,1,3,4).reshape(h,w,3);save(out,name+'.png');log(name,len(uniq),'->',len(ts));return out,len(ts)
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
    m.add(M.warden(),(-10.5,27,.6),np.pi-.6,1.35)
    m.add(M.scarab(),(3.1,9.0,.08),np.pi+.6,1.5);m.add(M.lancer(),(-.2,12.5,2.1),np.pi-.8,1.5)
    r=render(m,persp(320,224,225,160,136,.02,4),(0,0,2.0),16,sun=(-.55,-.5,.65),suncol=(1.1,.88,.7),amb=(.36,.28,.45),fog=(.42,.14,.34),fogd=150)
    y=np.linspace(0,1,224)[:,None,None];return r[...,:3]+(1-r[...,3:])*(np.array((.04,.0,.10))*(1-y)+np.array((.45,.15,.35))*y)
_,nt=bgpicture(title_scene(),'title',1010)
# logo, own palette with a ramp that the game cycles for the shine
def logo():
    im=np.zeros((88,320,4))
    for txt,cy,Wd in(('HOLLOW',24,206),('MERIDIAN',64,276)):
        t,w=S.letters(txt,None,(.45,.05,.12),1.9);p=Mesh();s=Wd/w;p.add(t,(-w/2,225/s,-3.5),0)
        lo=render(p,persp(320,88,225,160,cy+5*s,0,4),(0,0,-5.4),16,sun=(-.4,-1,.5),suncol=(.8,.75,.75),amb=(.4,.35,.4),shadow=0);im=im*(1-lo[...,3:])+lo
    return im
lg=logo();a=lg[...,3];rgb=lg[...,:3]/np.maximum(a[...,None],1e-3)
lp=[(0,0,0),(.15,0,.05)]+[(.3,.03,.08),(.45,.05,.1),(.62,.08,.1)]+[(.85,.15,.1),(1,.28,.08),(1,.42,.1),(1,.57,.14),(1,.72,.2),(1,.86,.3),(1,1,.55),(1,1,.85)]
q=quant(rgb,lp[2:],.06,range(2,13));q[a<.5]=0;k=q>0;e=np.zeros_like(k)
for dy in(-1,0,1,2):
    for dx in(-1,0,1,2): e|=np.roll(np.roll(k,dy,0),dx,1)
q[e&~k]=1;u,mp=reduce_tiles(q,999);LT=nt+1
put_=tiles(np.array(u).reshape(-1,8)).tobytes();aa=put('pics',put_);bb=put('pics',np.array([((LT+t)|(f&1)<<11|(f>>1)<<12|2<<13) for t,f in mp],'>u2').tobytes())
arr('u32','logo_ref',[aa,len(u),bb,40,11,LT]);arr('u16','logo_pal',[vdp(c) for c in lp]+[vdp((1,1,1)),vdp((.6,.6,.7)),vdp((1,1,1))]);log('logo',len(u),'title total',LT+len(u))
def ending():
    m=Mesh();S.ridge(m,None,150,190,6,20,30,(.35,.3,.6),11);S.ridge(m,None,80,110,2,7,34,(.25,.2,.4),12)
    for y in range(0,16):
        for x in range(-18,18): m.quad((x*8,y*8,0),(x*8+8,y*8,0),(x*8+8,y*8+8,0),(x*8,y*8+8,0),(.3,.25,.45) if (x+y)%2 else (.25,.2,.4))
        m.group()
    m.ball((40,300,55),45,24,16,(1,.85,.5),1.0);m.torus((40,300,55),80,3,(.2,.4,1),40,5,(.8,.8,1))
    m.add(M.courier(),(3.4,11,1.5),.5,1.7);m.add(M.gate(),(-7.5,22,0),.2,3.4);m.add(M.gate(),(-1,48,0),.1,3.4);m.add(M.spire(),(14,40,0),0,3);m.add(M.pylon(),(-24,46,0),0,3)
    o=render(m,persp(320,224,225,160,150,0,4),(0,0,1.8),16,sun=(.4,-.5,.6),suncol=(1,.9,.8),amb=(.4,.38,.55),fog=(.7,.45,.5),fogd=200)
    y=np.linspace(0,1,224)[:,None,None];return o[...,:3]+(1-o[...,3:])*(np.array((.1,.1,.4))*(1-y)+np.array((1,.65,.5))*y)
bgpicture(ending(),'ending',1200)
# ---------- cockpit art, font, effects (all palette 2)
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'cockpit.py')).read())
# ---------- maths tables
arr('s16','sintab',[round(32767*np.sin(i*2*np.pi/1024)) for i in range(1024+256)])
arr('u16','atantab',[round(np.arctan(i/2048)*65536/(2*np.pi)) for i in range(2049)]);arr('u16','sectab',[min(65535,round(32768/np.cos(np.arctan(i/2048)))) for i in range(2049)])
dd=[max(1,(i+.5)*32/512) for i in range(1450)];arr('u8','d_base',[min(110,round(FO/d)) for d in dd]);arr('u8','d_size',[int(np.argmin([abs(np.log(d/x)) for x in DIST])) for d in dd]);arr('u8','d_px',[min(255,round(FO/d*4)) for d in dd]);arr('u8','d_radar',[min(19,round(d*19/60)) for d in dd])
open('src/assets.c','w').write('#include "assets.h"\n'+"\n".join(C)+"\n");open('inc/assets.h','w').write('#pragma once\n#include "types_md.h"\n'+"\n".join(H)+"\n")
res=[]
for k,b in BINS.items(): open(f'res/{k}.bin','wb').write(b);res.append(f'BIN {k}_bin "{k}.bin" 256 256 0 NONE TRUE');print(k,len(b)//1024,'KB')
open('res/gfx.res','w').write("\n".join(res)+"\n");log('done')
