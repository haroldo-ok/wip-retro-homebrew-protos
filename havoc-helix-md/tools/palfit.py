"""choose two 15-colour scene palettes per circuit. PAL1 also carries the 7 sky colours. Day and alternate colours are fitted together (6-D)."""
import numpy as np
from track import *
def snap(c):return np.clip(np.round(np.asarray(c)/255*7),0,7)
LV=np.array([0,36,73,109,146,182,219,255.])
WT=np.array([1.5,2,1.2]*2)
def tilehist(ids,used):
    f,h,w=ids.shape;lut=np.zeros(512,np.int32);lut[used]=np.arange(len(used))
    t=lut[ids].reshape(f,h//8,8,w//8,8).swapaxes(2,3).reshape(-1,64);n=len(t);H=np.zeros((n,len(used)),np.float32)
    np.add.at(H,(np.repeat(np.arange(n),64),t.ravel()),1);return H
def kmeans(X,w,k,fixed,seed=0,it=40):
    rs=np.random.RandomState(seed);C=[f for f in fixed]
    if not C:C=[X[w.argmax()]]
    while len(C)<k+len(fixed):
        d=np.min([((X-c)**2).sum(1) for c in C],0)*w;C.append(X[d.argmax()].copy())
    C=np.array(C)
    for _ in range(it):
        a=((X[:,None]-C[None])**2).sum(2).argmin(1)
        for j in range(len(fixed),len(C)):
            m=a==j
            if w[m].sum()>0:C[j]=(X[m]*w[m,None]).sum(0)/w[m].sum()
    return C
def fit(i,th):
    ids=np.load(f'../gen/ids{i}.npy',mmap_mode='r');S=np.array(ids[::9]);cnt=np.bincount(S.ravel(),minlength=512);used=np.nonzero(np.bincount(np.array(ids[::3]).ravel(),minlength=512))[0];used=used[used>0]
    X=np.hstack([idrgb(th),idrgb(th,True)])[used];X6=X*WT
    sky=np.array([[int(th[k]['sky'][q][j:j+2],16) for k in('day','alt') for j in(0,2,4)] for q in range(7)],float)
    H=tilehist(np.where(S==0,used[0],S),used);H0=(S==0).reshape(len(S),22,8,40,8).sum((2,4)).reshape(-1);H[:,0]-=H0
    H=H[(H>0).sum(1)>0];H=np.minimum(H,40)**.75
    core=[int(np.nonzero(used==(m|2<<5))[0][0]) for m in(6,7,8,9,10,4)]
    fx=X6[core]
    g=[int(max(z,key=lambda j:-used[j])) for q in(2,1,0) for z in[np.nonzero((used&127)==(16|q<<5))[0]] if i!=1 and len(z)][:2]
    fy=X6[[int(np.nonzero(used==(m|2<<5))[0][0]) for m in(6,7,4)]+g];fy=np.vstack([fy,sky*WT])
    p0=kmeans(X6,H.sum(0),15-len(fx),fx);p1=kmeans(X6,H.sum(0)*((X6[:,None]-p0[None])**2).sum(2).min(1),8-(len(fy)-7),fy)
    q=lambda P:(LV[snap(P/WT).astype(int)])*WT
    for r in range(25):
        d0=((X6[:,None]-q(p0)[None])**2).sum(2).min(1);d1=((X6[:,None]-q(p1)[None])**2).sum(2).min(1)
        e0=H@d0;e1=H@d1;a=e1<e0
        if r%8==0:print(i,r,'err',np.minimum(e0,e1).mean(),a.mean())
        p0=kmeans(X6,H[~a].sum(0)+1e-3,15-len(fx),fx);p1=kmeans(X6,H[a].sum(0)*(1 if r>6 else ((X6[:,None]-p0[None])**2).sum(2).min(1))+1e-3,8-(len(fy)-7),fy)
    P=[snap(p/WT).astype(int) for p in(p0,p1)]                      # 15x6 levels
    n=len(fy)-7;P[1]=np.vstack([P[1][:n],P[1][n+7:],P[1][n:n+7]])
    D=[((X6[:,None]-(LV[p]*WT)[None])**2).sum(2) for p in P]
    lut=np.zeros((2,512),np.uint8);er=np.zeros((2,512),np.float32)
    for k in(0,1):lut[k,used]=D[k].argmin(1)+1;er[k,used]=D[k].min(1)
    return P,lut,er
if __name__=='__main__':
    import pickle
    r=[fit(i,THEMES[i]) for i in range(3)];pickle.dump(r,open('../gen/pal.pkl','wb'))
    from PIL import Image
    for i in range(3):
        P,lut,er=r[i];ids=np.load(f'../gen/ids{i}.npy',mmap_mode='r');n=len(ids);R=[]
        for r_ in range(4):
            row=[]
            for k in range(2):
                f=np.array(ids[(r_*2+k)*n//8+5]);t=f.reshape(22,8,40,8);e=[er[q][t].sum((1,3)) for q in(0,1)];pick=np.repeat(np.repeat(e[1]<e[0],8,0),8,1)
                o=np.where(pick,lut[1][f]+16,lut[0][f]);v=3*(k^(r_//2&1))
                c=np.zeros((32,3));c[1:16]=LV[P[0][:,v:v+3]];c[17:]=LV[P[1][:,v:v+3]];c[0]=c[16]=c[16+12];row.append(c[o].astype(np.uint8))
            R.append(np.hstack(row))
        Image.fromarray(np.vstack(R)).resize((1280,1408),0).save(f'../shots/q{i}.png')
