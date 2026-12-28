import numpy as np
B4=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])
BAY=(np.tile(B4,(2,2))+.5)/16-.5
ALL=np.array([[r,g,b] for b in range(4) for g in range(4) for r in range(4)])*85.
WT=np.array([1.,1.35,.75])
def pick(px,n=16,fixed=(),strength=52,seed=0):
    """choose n of the 64 hardware colours minimising error on dithered samples"""
    rng=np.random.RandomState(seed); s=px.reshape(-1,3)[rng.choice(px.size//3,60000)].astype(float)
    s=s+rng.uniform(-.5,.5,(len(s),1))*strength
    q,c=np.unique((s/12).round(),axis=0,return_counts=True); q=q*12; c=c**.7
    D=(((q[:,None]-ALL[None])*WT)**2).sum(2); sel=list(fixed)
    while len(sel)<n:
        cur=D[:,sel].min(1) if sel else np.full(len(q),1e6)
        g=[(np.maximum(0,cur-D[:,j])*c).sum() if j not in sel else -1 for j in range(64)]; sel.append(int(np.argmax(g)))
    for _ in range(4):
        for i in range(len(fixed),n):
            o=sel[:i]+sel[i+1:]; cur=D[:,o].min(1)
            g=[(np.maximum(0,cur-D[:,j])*c).sum() if j not in o else -1 for j in range(64)]; sel[i]=int(np.argmax(g))
    return sorted(sel)
def dither(px,sel,strength=52):
    h,w=px.shape[:2]; b=np.tile(BAY,(h//8+1,w//8+1))[:h,:w,None]*strength
    P=ALL[sel]; v=px.astype(np.float32)+b
    return (((v[:,:,None]-P)*WT)**2).sum(3).argmin(2).astype(np.uint8)
def planar(t):
    t=np.asarray(t).reshape(8,8); o=bytearray()
    for r in t:
        for p in range(4): o.append(sum(((int(v)>>p)&1)<<(7-i) for i,v in enumerate(r)))
    return bytes(o)
