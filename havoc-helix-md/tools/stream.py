"""encode the circuits. usage: stream.py lambda [every]"""
import sys,os,numpy as np,pickle,ctypes
from multiprocessing import Pool
from rast import lib,P
L=lib('codec');L.encode.argtypes=[ctypes.c_void_p,ctypes.c_float,ctypes.c_int,ctypes.c_int]+[ctypes.c_void_p]*3
from palfit import LV,WT
PAL=pickle.load(open('../gen/pal.pkl','rb'))
def cdist(i):
    o=np.zeros((2,16,16),np.float32)
    for q in(0,1):
        X=np.vstack([np.zeros(6),LV[PAL[i][0][q]]*WT]);d=np.sqrt(((X[:,None]-X[None])**2).sum(2))/60;d=d+d**2*.3+(d>0)*.4
        if 1:d[0,1:]=np.maximum(d[0,1:],2.5);d[1:,0]=d[0,1:]    # sky/solid confusion always hurts
        d[0,0]=0;o[q]=d
    return o
def theme(i):L.set_theme(P(cdist(i)),P(PAL[i][1]),P(PAL[i][2]))
def go(a):
    i,p,lam=a;st=np.zeros(8,np.int32);out=np.zeros(20000,np.uint8)
    global cur
    if cur!=i:cur=i;theme(i);L.set_pairs(P(pairs[i]),256);L.set_lib(P(libs[i][0]),P(libs[i][1]),len(libs[i][1]));ID[i]=np.load(f'../gen/ids{i}.npy',mmap_mode='r')
    fr=np.ascontiguousarray(ID[i][p]);n=L.encode(P(fr),lam,280,CYC,P(out),P(st),None);return out[:n].tobytes(),st[:5].tolist()
cur=-1;ID={};CYC=int(os.environ.get('CYC','150000'));NL=int(os.environ.get('NL','4096'))
if __name__=='__main__':
    lam=float(sys.argv[1]);ev=int(sys.argv[2]) if len(sys.argv)>2 else 1
    if not os.path.exists('../gen/dict.npy') or '-d' in sys.argv:
        L.collect_begin();pairs=[]
        for i in range(3):
            theme(i);pc=np.zeros((2,16,16),np.uint32);ids=np.load(f'../gen/ids{i}.npy');L.collect(P(ids),len(ids),P(pc))
            pc=pc+pc.transpose(0,2,1)*.6;o=np.argsort(-pc.ravel(),kind='stable')[:256];pairs.append(np.array([(k>>8,k>>4&15,k&15) for k in o],np.int32));print('pairs',i,(pc>0).sum())
        d=np.zeros(4096,np.uint64);n=L.build_dict(P(d),4096);print('dict',n);np.save('../gen/dict.npy',d);np.save('../gen/pairs.npy',np.array(pairs))
    if not os.path.exists('../gen/libs.pkl') or '-d' in sys.argv or '-l' in sys.argv:
        libs=[]
        for i in range(3):
            theme(i);ids=np.load(f'../gen/ids{i}.npy');o=np.zeros((NL,64),np.uint8);p=np.zeros(NL,np.int32);n=L.lib_build(P(ids),len(ids),NL,5,P(o),P(p),1);libs.append((o[:n].copy(),p[:n].copy()))
        pickle.dump(libs,open('../gen/libs.pkl','wb'))
    libs=pickle.load(open('../gen/libs.pkl','rb'));d=np.load('../gen/dict.npy');pairs=np.load('../gen/pairs.npy').astype(np.int32);pairs=[np.ascontiguousarray(p) for p in pairs];L.set_dict(P(d),4096);L.reset()
    tot=0;R=[]
    with Pool(2) as pool:
        for i in range(3):
            N=len(np.load(f'../gen/ids{i}.npy',mmap_mode='r'));r=pool.map(go,[(i,p,lam) for p in range(0,N,ev)],chunksize=8)
            s=np.array([x[1] for x in r]);b=sum(len(x[0]) for x in r);tot+=b*ev;R.append([x[0] for x in r])
            print(i,'bytes/frame',b/len(r),'tiles',s[:,0].mean(),s[:,0].max(),'cyc',s[:,1].mean(),s[:,1].max(),'capped',(s[:,3]>0).mean(),'D',s[:,4].mean(),flush=True)
    print('total',tot)
    if ev==1:pickle.dump(R,open('../gen/stream.pkl','wb'))
    # comparison picture
    out=np.zeros(20000,np.uint8);st=np.zeros(8,np.int32);pics=[]
    for i,p in((0,5),(0,380),(1,75),(1,140),(2,75),(2,400)):
        theme(i);L.set_pairs(P(pairs[i]),256);L.set_lib(P(libs[i][0]),P(libs[i][1]),len(libs[i][1]));fr=np.ascontiguousarray(np.load(f'../gen/ids{i}.npy',mmap_mode='r')[p]);sh=np.zeros((176,320),np.uint8);L.encode(P(fr),lam,280,CYC,P(out),P(st),P(sh))
        c=np.zeros((32,3));c[1:16]=LV[PAL[i][0][0][:,:3]];c[17:]=LV[PAL[i][0][1][:,:3]];c[0]=c[16]=(100,140,200) if i!=1 else (70,30,100);pics.append(c[sh].astype(np.uint8))
    from PIL import Image
    Image.fromarray(np.vstack([np.hstack(pics[k:k+2]) for k in(0,2,4)])).resize((1280,1056),0).save('../shots/enc.png')
