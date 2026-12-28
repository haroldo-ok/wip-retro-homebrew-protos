import sys,os,time,struct,numpy as np
sys.path.insert(0,os.path.dirname(__file__))
from world import *
SLOT0=168;NV=216;NX=NV     # tile slots 168..383 hold scenery
SMAX=int(os.environ.get('SMAX',134));UCAP=int(os.environ.get('UCAP',82));DTH=float(os.environ.get('DTH',14))
def tiles(f):
    h,w=f.shape;return f.reshape(h//8,8,w//8,8).transpose(0,2,1,3).reshape(-1,64)
class Dict:
    def __init__(s):s.T=np.zeros((70000,64),np.uint8);s.n=0;s.ex={};s.V=None
    def level(s,lv):
        s.pal=np.array(PAL[lv],np.float32);s.V=np.zeros((70000,192),np.float32);s.N=np.zeros(70000,np.float32)
        if s.n:s.V[:s.n]=s.vec(s.T[:s.n]);s.N[:s.n]=(s.V[:s.n]**2).sum(1)
    def vec(s,t):return s.pal[t].reshape(len(t),192)
    def get(s,t,th):
        k=t.tobytes()
        if k in s.ex:return s.ex[k]
        v=s.vec(t[None])[0]
        if th>0 and s.n:
            d=s.N[:s.n]-2*(s.V[:s.n]@v)+(v*v).sum();j=int(d.argmin())
            if d[j]<=th:return j
        i=s.n;s.T[i]=t;s.V[i]=v;s.N[i]=(v*v).sum();s.n+=1;s.ex[k]=i;return i
def dist(a,b):
    return np.maximum((a*a).sum(1)[:,None]+(b*b).sum(1)[None]-2*a@b.T,0)
def ntops(old,new,rows=None):
    """old/new: arrays of slots over a run of cells"""
    out=bytearray();i=0;n=len(new);last=0
    while i<n:
        if old[i]==new[i]:i+=1;continue
        sk=i-last
        while sk:k=min(sk,63);out.append(k);sk-=k
        j=i
        while j<n and new[j]==new[i] and j-i<48:j+=1
        if j-i>=4:
            out+=bytes([64+j-i])+struct.pack('<H',int(new[i]));i=j
        else:
            j=i;hi=new[i]>>8;same=0
            while j<n and j-i<48 and new[j]>>8==hi:
                if j+4<=n and (new[j:j+4]==new[j]).all() and old[j]!=new[j]:break
                if old[j]==new[j]:
                    same+=1
                    if same>=4:j-=3;break
                else:same=0
                j+=1
            if same and same<4:
                while j>i and old[j-1]==new[j-1]:j-=1
            out+=bytes([128+j-i,int(hi)])+bytes(int(v)&255 for v in new[i:j]);i=j
        last=i
    out.append(0);return bytes(out)
class Enc:
    def __init__(s,d):
        s.d=d;s.res=np.full(NX,-1);s.nt=[np.full(28*32,-1),np.full(28*32,-1)];s.vis=np.arange(768);s.cur=0;s.steps=[];s.err=[];s.up=[];s.age=np.zeros(NX);s.t=0
    def emit(s,ups,nt,flip):
        b=bytearray([len(ups)])
        for sl,i in sorted(ups):b+=struct.pack('<BH',sl,i)   # NB slot stored -160, fits u8 except extra pool (see split)
        s.steps.append(bytes(b+nt));s.up.append((len(ups),len(nt)))
    def video(s,f,row0=0,ucap=UCAP,dth=None,eps=5,smax=SMAX,textrow=99):
        """f: 256 x 8n picture placed at name-table row row0 (28-row ring)"""
        s.t+=1;t=tiles(f);n=len(t);cells=(row0*32+np.arange(n))%896;u,inv,cnt=np.unique(t,axis=0,return_inverse=True,return_counts=True);inv=inv.ravel()
        V=s.d.vec(u);shown=np.array(sorted(set(s.nt[s.cur][s.vis])))-SLOT0;shown=shown[shown>=0]
        R=np.array([k for k in range(NV) if s.res[k]>=0],int);RV=s.d.V[s.res[R]]
        D=np.concatenate([dist(V,RV),dist(V,V)],1);nr=len(R);D[D<1e-3]=0
        fl=(u==u[:,:1]).all(1);D[fl]=np.where(D[fl]>0,D[fl]*6+60,0)
        w=cnt.astype(np.float32)
        if textrow<99:                               # lettering must stay exact
            tx=np.unique(inv[textrow*32:]);w[tx]*=40;D[tx]=np.where(D[tx]>0,D[tx]*4+90,0);keepx=set(tx.tolist())
        else:keepx=()
        cur=np.full(len(u),400.,np.float32);pick=[];nn=0;fresh=0
        free=NV-len(shown);isshown=np.isin(R,shown)
        av=np.ones(D.shape[1],bool);bonus=np.ones(D.shape[1],np.float32);bonus[:nr]=1.25
        while len(pick)<smax:
            b=(np.maximum(cur[:,None]-D,0)*w[:,None]).sum(0)*bonus;b[~av]=0
            j=int(b.argmax())
            if b[j]<eps:break
            pick.append(j);av[j]=False;cur=np.minimum(cur,D[:,j])
            if j>=nr:nn+=1;fresh+=1
            elif not isshown[j]:fresh+=1
            if nn>=ucap or fresh>=free:av[nr:]=False
            if fresh>=free:av[:nr]&=isshown
        P=np.array(pick);a=P[D[:,P].argmin(1)]     # assignment
        used=set(a.tolist());slot={}
        keep={int(R[j]) for j in used if j<nr}
        fr=[k for k in range(NV) if k not in keep and k not in set(shown.tolist())];fr.sort(key=lambda k:s.age[k])
        ups=[]
        # allocate in raster order so neighbours share the high byte
        for c in range(n):
            j=int(a[inv[c]])
            if j in slot:continue
            if j<nr:slot[j]=int(R[j])
            else:
                i=s.d.get(u[j-nr],0 if fl[j-nr] or (j-nr) in keepx else DTH if dth is None else dth);ex=[k for k in range(NV) if s.res[k]==i and (k in keep or k in fr)]
                if ex:k=ex[0];(k in fr) and fr.remove(k);keep.add(k)
                else:k=fr.pop(0);s.res[k]=i;ups.append((k,i))
                slot[j]=k
        for k in slot.values():s.age[k]=s.t
        new=np.array([slot[int(a[q])] for q in inv])+SLOT0
        h=1-s.cur;tb=s.nt[h].copy();tb[cells]=new;ops=ntops(s.nt[h],tb);s.nt[h]=tb;s.vis=cells
        s.cur=h;s.emit(ups,ops,1)
        g=s.pic();s.err.append(float((g!=f).mean()));return g
    def pic(s):
        return s.d.T[s.res[s.nt[s.cur][s.vis]-SLOT0]].reshape(-1,32,8,8).transpose(0,2,1,3).reshape(-1,256)
def bits(m):
    m=m.reshape(12,16,16,16).mean((1,3))>.4
    return b''.join(struct.pack('<H',sum(1<<i for i,v in enumerate(r) if v)) for r in m)
def over(w,e,yp,sc,ucap=UCAP,last=False):
    """overhead frame. The table is a ring locked to the ground, so hardware scrolling moves the
    ground smoothly at 60 Hz and only what stands above it is redrawn."""
    scry=(-sc)%224;y0=-12-((scry-12)%8)
    if last:y0=-16
    f,d=w.top(yp,y0,224 if last else 216)
    m=bits(d[-y0:-y0+192]<224)             # anything standing above flight level
    return e.video(f,((scry+y0)%224)//8,ucap,5,1.5)[-y0:-y0+192],m
def level(d,lv,prev):
    from PIL import Image
    d.level(lv);w=World(lv);e=Enc(d);K1=224*w.k1//TOPSTEP;K2=-(-224*w.k2//TOPSTEP);pics=[];masks=[]
    m2=[];guns=[]
    for k in range(K1+1):
        g,m=over(w,e,w.y1-(K1-k)*TOPSTEP,k*TOPSTEP,SMAX if k==0 else UCAP);masks.append(m)
        if k in(0,40,90,150,200,K1):pics.append(g)
    n1=len(e.steps);N=N_T*2+N_C[lv]
    for i in range(1,N+1):
        f,z=w.frame(i);g=e.video(f)
        masks.append(bits((z>165)&(z<207)&(np.arange(192)[:,None]<186)));guns.append([v[1:] for v in w.guns])
        if i in(6,12,40,100,170,220,N-28,N-8):pics.append(g)
    n2=len(e.steps)
    for k in range(K2+1):
        if k==0:m2.append(m2 and 0 or bytes(24));continue
        sc=min(k*TOPSTEP,224*w.k2);g,m=over(w,e,w.y2+sc,sc,last=k==K2);m2.append(m)
        if k in(40,K2):pics.append(g)
    u=np.array(e.up[1:n1]);print('  overhead ups',u[:,0].mean(),'nt',u[:,1].mean(),'err',np.mean(e.err[:n1]),'max',max(e.err[:n1]));u=np.array(e.up[n1:n2]);er=np.array(e.err)
    print(lv,'steps',n1,n2,len(e.steps),'dict',d.n,'ups',u[:,0].mean(),u[:,0].max(),'nt',u[:,1].mean(),u[:,1].max(),'err',er.mean(),er.max(),flush=True)
    if prev:
        while len(pics)%6:pics.append(pics[-1]*0)
        im=np.concatenate([np.concatenate([show(f,lv) for f in pics[a:a+6]],1) for a in range(0,len(pics),6)],0)
        Image.fromarray(im).save(f'prev/e{lv}.png')
    return w,e,n1,n2,(masks,m2,guns)
if __name__=='__main__':
    import pickle
    d=Dict();res=[]
    for lv in range(4):
        t=time.time();w,e,n1,n2,m=level(d,lv,True);res.append((e.steps,n1,n2,m,w.turrets,w.obst,w.c0));print(time.time()-t,'s','bytes',sum(map(len,e.steps)))
    import intro
    e=Enc(d);ist=[];pr=[]
    IU,IE,IS=int(os.environ.get('IU',82)),float(os.environ.get('IE',3)),int(os.environ.get('IS',134))
    for p,a,rain in intro.shots():
        d.level(p);ist.append((len(e.steps),p,rain))
        for k in range(3):e.video(a[0],0,SMAX if not e.up else IU,None,IE,IS,21)      # built up behind a black screen
        for k,f in enumerate(a):
            g=e.video(f,0,IU,None,IE,IS,21)
            if k in(18,40):pr.append(show(g,p))
        ist[-1]+=(len(e.steps),)
    from PIL import Image;Image.fromarray(np.concatenate([np.concatenate(pr[k::2],1) for k in(0,1)],0)).save('prev/ienc.png')
    print('intro steps',len(e.steps),ist,'err',np.mean(e.err),'dict',d.n,'ups',np.mean([u[0] for u in e.up]))
    pickle.dump((d.T[:d.n],res,(e.steps,ist)),open('gen/enc.pkl','wb'));print('dict KB',d.n/32,'stream KB',sum(sum(map(len,r[0])) for r in res)/1024)
