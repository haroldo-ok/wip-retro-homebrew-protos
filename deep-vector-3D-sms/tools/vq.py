"""Lossy stereo-shared tile-stream encoder. Every frame = 32x18 cells (tile id, flips)."""
import numpy as np, pickle, sys
from quant import *
CW,CH=32,18; NC=CW*CH
S_=258
HY,CMAX=.14,380
K=np.zeros((64,64),np.float32)
for y in range(8):
    for x in range(8):
        for dy in(-1,0,1):
            for dx in(-1,0,1):
                if 0<=y+dy<8 and 0<=x+dx<8: K[y*8+x,(y+dy)*8+x+dx]+=1
K/=K.sum(1,keepdims=True)
def feat(rgb): # n,64,3 -> n,f
    v=rgb.astype(np.float32)/255*WT.astype(np.float32)
    return np.concatenate([np.einsum('ij,njc->nic',K,v).reshape(len(v),-1),.35*v.reshape(len(v),-1)],1)
def cells(ix): return ix.reshape(CH,8,CW,8).transpose(0,2,1,3).reshape(NC,64)
FL=[np.arange(64).reshape(8,8)[::(-1 if f&2 else 1),::(-1 if f&1 else 1)].ravel() for f in range(4)]
class World:
    def __init__(s,sel): s.P=ALL[sel]; s.sel=sel; s.t=np.zeros((60000,64),np.uint8); s.f=np.zeros((60000,384),np.float32); s.q=np.zeros(60000,np.float32); s.n=0; s.ix={}
    def add(s,t):
        k=t.tobytes()
        if k in s.ix: return s.ix[k]
        i=s.n; s.n+=1; s.ix[k]=i; s.t[i]=t; s.f[i]=feat(s.P[t][None])[0]; s.q[i]=(s.f[i]**2).sum(); return i
def dist(A,B,qb=None):
    qb=(B**2).sum(1) if qb is None else qb
    return np.maximum(0,(A**2).sum(1)[:,None]+qb[None]-2*A@B.T)
def encode(W,img,ideal,prev,U,M,lam_up,lam_new,extra=(),pull=()):
    """img: dithered index; ideal: rgb. prev=(ids,flips) or None. returns ids,flips,err"""
    c=cells(img); FT=np.concatenate([feat(W.P[c[:,FL[f]]]) for f in range(4)]) # targets under flip
    def D(F,q):
        d=dist(FT,F,q).reshape(4,NC,-1); return d.min(0),d.argmin(0)
    pset=prev[2] if prev else np.zeros(0,int)
    # candidates: best dictionary matches + fresh tiles
    cand=set(extra)
    if W.n:
        best=np.full(NC,1e9);bi=np.zeros(NC,int)
        for a in range(0,W.n,8192):
            d,_=D(W.f[a:min(W.n,a+8192)],W.q[a:min(W.n,a+8192)]); j=d.argmin(1); v=d[np.arange(NC),j]; m=v<best; best[m]=v[m]; bi[m]=j[m]+a
        cand|=set(bi.tolist())
    cand=np.array(sorted(cand-set(pset.tolist())),int)
    # canonical fresh
    canon=np.array([min((c[i][FL[f]].tobytes() for f in range(4))) for i in range(NC)],object)
    fresh=[np.frombuffer(k,np.uint8) for k in sorted(set(canon)) if k not in W.ix]
    ff=feat(W.P[np.array(fresh)]) if fresh else np.zeros((0,384),np.float32)
    F=np.concatenate([W.f[pset],W.f[cand],ff]); d,fl=D(F,None)
    np_,nc=len(pset),len(cand); lam=np.concatenate([np.zeros(np_),np.full(nc,lam_up),np.full(len(fresh),lam_new)])
    cur=d[:,:np_].min(1) if np_ else np.full(NC,50.)
    pick=list(range(np_)); room=min(U,S_-np_)
    dm=d.copy()
    while room>0 and nc+len(fresh):
        g=np.maximum(0,cur[:,None]-dm).sum(0)-lam; j=int(g.argmax())
        if g[j]<=0: break
        pick.append(j); cur=np.minimum(cur,dm[:,j]); room-=1
    pick=np.array(pick); rem=pick
    if prev:
        pi=np.searchsorted(pset,prev[0]); dp=dist(FT.reshape(4,NC,-1)[prev[1],np.arange(NC)],W.f[pset])[np.arange(NC),pi]
    while True:
        sub=d[:,rem]; a=sub.argmin(1); bd=sub.min(1)
        if prev:
            loc={p:i for i,p in enumerate(rem)}; li=np.array([loc.get(p,-1) for p in pi]); ok=li>=0
            gain=np.where(ok,dp-bd,1e3); chg=gain>HY
            if chg.sum()>CMAX: o=np.argsort(-gain); chg[:]=False; chg[o[:max(CMAX,(~ok).sum())]]=True
            keep=~chg; a=np.where(keep,li,a)
        used=np.unique(a)
        if len(used)<=M: break
        s2=sub[:,used]; o=np.partition(s2,1,axis=1); b1=s2.argmin(1); loss=np.bincount(b1,o[:,1]-o[:,0],minlength=len(used))
        loss+=np.bincount(np.searchsorted(used,a),minlength=len(used))*.02
        kill=np.argsort(loss)[:max(1,(len(used)-M)//3)]; rem=rem[np.delete(used,kill)]
    pick=rem; ch=pick[a]; flip=fl[np.arange(NC),ch]; bd=sub[np.arange(NC),a]
    if prev: flip=np.where(keep,prev[1],flip)
    ids=np.zeros(NC,int)
    for i in range(NC):
        j=ch[i]; ids[i]=pset[j] if j<np_ else cand[j-np_] if j<np_+nc else W.add(fresh[j-np_-nc])
    res=np.unique(ids)
    if prev and len(pull):  # preload tiles the clip's last frame needs
        held=np.intersect1d(pset,pull); res=np.union1d(res,held)
        need=np.setdiff1d(pull,np.union1d(res,pset)); n=min(U-len(np.setdiff1d(res,pset)),S_-len(np.union1d(pset,res)),len(need))
        if n>0: res=np.union1d(res,need[:n])
    return ids,flip,res,bd.mean()
def draw(W,fr):
    t=W.t[fr[0]]; t=np.stack([t[i][FL[f]] for i,f in enumerate(fr[1])])
    return W.P[t.reshape(CH,CW,8,8).transpose(0,2,1,3).reshape(CH*8,CW*8)].astype(np.uint8)
def run(w,U=64,M=186,lu=.25,ln=.7,M0=138):
    global HY
    from worlds import NP,CLIP
    z=np.load('cache/frames.npz'); J=z['jobs']; m=J[:,0]==w; J=J[m]; px=z['px'][m]
    sel=pick(np.concatenate([px[::3].reshape(-1,3)])); W=World(sel)
    dd=[dither(p,sel,48) for p in px]; get=lambda k,i:next(n for n in range(len(J)) if J[n,1]==k and J[n,2]==i)
    err=[];clips=[]
    r=encode(W,dd[get(0,0)],None,None,M0,M0,.05,.05); L0=r[:3]
    def clip(k,n):
        s=[L0]
        for i in range(1,n):
            left=n-i; mm=M if left>3 else 150
            r=encode(W,dd[get(k,i)],None,s[-1],U,mm,lu,ln,pull=L0[2] if left<=3 else ()); s.append(r[:3]); err.append(r[3])
        return s+[L0]
    clips=[clip(0,NP)]+[clip(k,CLIP) for k in range(1,6)]
    T=[(a,b) for c in clips for a,b in zip(c,c[1:])]
    up=[len(np.setdiff1d(b[2],a[2])) for a,b in T]; un=[len(np.union1d(b[2],a[2])) for a,b in T]
    cc=[((a[0]!=b[0])|(a[1]!=b[1])).sum() for a,b in T]
    print('world',w,'tiles',W.n,'err %.3f %.3f'%(np.mean(err),max(err)),'uploads',np.mean(up),max(up),'union',max(un),'cells',np.mean(cc),max(cc),sorted(cc)[-12:],flush=True)
    pickle.dump((sel,W.t[:W.n].copy(),clips),open(f'cache/w{w}.pkl','wb'))
    from PIL import Image
    pairs=[(0,5),(1,14),(3,21),(5,28)]
    im=np.concatenate([np.concatenate([px[get(*p)],W.P[dd[get(*p)]].astype(np.uint8),draw(W,clips[p[0]][p[1]])],0) for p in pairs],1)
    Image.fromarray(im).save(f'shots/vq{w}.png')
if __name__=='__main__': run(int(sys.argv[1]))
