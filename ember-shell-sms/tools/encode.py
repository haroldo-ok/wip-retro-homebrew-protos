import sys,time,numpy as np,ctypes,pickle
from PIL import Image
from levels import *;from mesh import render
E_=ctypes.CDLL('tools/enc.so');P=lambda a:a.ctypes.data_as(ctypes.c_void_p)
NS,NC,S0=348,672,100
def choose_pal(rgbs,str_,force=()):
    a=rgbs.reshape(-1,3);B=np.random.default_rng(0).random(len(a))-.5
    q=np.clip(np.round((a+B[:,None]*str_*1.2)*3),0,3).astype(int);h=np.bincount(q[:,0]*16+q[:,1]*4+q[:,2],minlength=64).astype(float)**.72
    C=np.array([[r,g,b] for r in range(4) for g in range(4) for b in range(4)])/3;dm=((C[:,None]-C[None])**2*np.array([.9,1.4,.7])).sum(-1)
    S=[i for i in range(64) if h[i]>0]
    while len(S)>16:
        d=dm[:,S];ix=np.argsort(d,1);m1=d[np.arange(64),ix[:,0]];m2=d[np.arange(64),ix[:,1]];cost=[(h*(m2-m1))[ix[:,0]==j].sum()+(1e9 if S[j] in force else 0) for j in range(len(S))]
        S.pop(int(np.argmin(cost)))
    S=S+[0]*(16-len(S));S.sort(key=lambda i:C[i].sum());return np.array(S),(C[S]*255).round().astype(np.uint8)
def quant(im,pal,str_):
    im=np.ascontiguousarray(im,np.float32);o=np.zeros(im.shape[:2],np.uint8);E_.quant(o.size,P(im),P(pal),ctypes.c_float(str_),P(o),im.shape[1]);return o
def decode(slots,nt,D,S=S0):
    out=np.zeros((168,256),np.uint8)
    for c in range(NC):
        t=D[slots[(nt[c]&511)-S]];f=nt[c]>>9
        if f&1:t=t[:,::-1]
        if f&2:t=t[::-1]
        out[c//32*8:c//32*8+8,c%32*8:c%32*8+8]=t
    return out
def frames(i):
    if i<3: return np.load(f'gen/frames{i}.npy',mmap_mode='r')
    return np.load('gen/arena.npy')[i-3:i-2]
def compact(r,first):          # move an arena's tiles to slots first.. so sprite tiles can use the rest
    nt=r['nt'][0];sl=r['sl'][0];used=sorted(set((nt&511)-S0));assert len(used)<=NS-first,len(used);m={u:first+i for i,u in enumerate(used)};n2=np.zeros_like(sl)
    for u,v in m.items(): n2[v]=sl[u]
    r['sl'][0]=n2;r['nt'][0]=[(m[(int(c)&511)-S0]+S0)|(int(c)&0xfe00) for c in nt]
def run(params,save=None,lv=range(3),STR=float(__import__('os').environ.get('STR','.2'))):
    U,Dm,thr,hy,dthr=params;E_.dict_reset(120000);res=[]
    for i in lv:
        if LITE and i in(1,2): res.append(None);continue
        fr=frames(i);U,Dm,thr,hy,dthr=params if i<3 else (60,274,60,60,60)
        S,pal=choose_pal(np.asarray(fr[::17 if len(fr)>1 else 1,::2,::2],np.float32)/255,STR)
        q=np.stack([quant(np.asarray(f,np.float32)/255,pal,STR) for f in fr]);n=len(q)
        sl=np.zeros((n,NS),np.uint16);nt=np.zeros((n,NC),np.uint16);st=np.zeros((n,4),np.int32)
        nd=E_.encode(n,P(q),P(pal),U,Dm,thr,hy,dthr,P(sl),P(nt),P(st))
        print(i,'dict',nd,'up mean/max',st[-190:,0].mean(),st[1:,0].max(initial=0),'nt',st[-190:,1].mean(),st[1:,1].max(initial=0),'uniq',st[:,2].mean(),'err',st[:,3].mean(),st[:,3].max(),flush=True)
        res.append(dict(S=S,pal=pal,q=q,sl=sl,nt=nt,st=st))
    D=np.zeros((nd,64),np.uint8);E_.dict_get(P(D));D=D.reshape(-1,8,8)
    return res,D

if __name__=='__main__':
    import stages as ST
    if 'render' in sys.argv:
        for i in range(1 if LITE else 3):
            m,c=BUILD[i]();p,o=m.bake(c['sun'],c['sunc'],c['amb'],48,3.);cp=campath(LV[i])
            np.save(f'gen/frames{i}.npy',np.stack([(np.clip(render(p,o,q,F,128,HOR,PW,PH,3,c['sky'],c['fog'],c['f0'],c['f1'],40)[...,:3],0,1)*255).astype(np.uint8) for q in cp]))
        np.save('gen/arena.npy',(np.clip(np.stack([ST.arena(i) for i in range(3)]),0,1)*255).astype(np.uint8))
    a=[int(x) for x in sys.argv[1].split(',')];res,D=run(a,lv=range(6))
    for r in res[3:]: compact(r,72)
    pickle.dump((res,D),open('gen/enc.pkl','wb'))
    nb=sum((r['st'][1:,0]*8+r['st'][1:,1]*4).sum() for r in res if r);print('MB tiles',len(D)*32/2**20,'recs',nb/2**20)
    R=[]
    for i,r in enumerate(res):
        if not r: continue
        ks=(14,40,80,130) if i<3 else (0,)
        def im(k):
            return r['pal'][decode(r['sl'][k],r['nt'][k],D)]
        R.append(np.concatenate([im(k) for k in ks]+[np.zeros((168,256*(4-len(ks)),3),np.uint8)],1))
    Image.fromarray(np.concatenate(R)).save('shots/enc.png')
