import ctypes,numpy as np,sys
from PIL import Image
L=ctypes.CDLL('gen/render.so');f=np.ctypeslib.ndpointer(np.float32);b=np.ctypeslib.ndpointer(np.uint8)
L.samples.argtypes=[ctypes.c_int,ctypes.c_int,f];L.kmeans.argtypes=[f,ctypes.c_int,f,ctypes.c_int,ctypes.c_int];L.kmeans.restype=ctypes.c_double
L.quant.argtypes=[f,ctypes.c_int];L.table.argtypes=[f,ctypes.c_int,b];L.table.restype=ctypes.c_double
L.floorimg.argtypes=[ctypes.c_float]*3+[f]
K=104;nf=260
P=np.zeros((nf*384,64),np.float32);L.samples(nf,1,P)
rng=np.random.default_rng(2);C=P[rng.choice(len(P),K,False)].copy()
C[0]=0;C[1]=1
print('kmeans',L.kmeans(P,len(P),C,K,45));L.quant(C,K)
T=np.zeros(51*16384,np.uint8);print('table err/64px',L.table(C,K,T))
(T+88).tofile('gen/floor.bin');np.save('gen/floorC.npy',np.round(C*4).astype(np.uint8))
def img(h,ph):
    r=np.zeros((96,256));
    for c in range(384):
        k=T[(h*3+c//128)*16384+ph*128+c%128];y,x=divmod(c,32);r[y*8:y*8+8,x*8:x*8+8]=C[k].reshape(8,8)
    return r
o=[]
for h,ph in((0,0),(5,37),(11,90),(16,20)):
    a=np.zeros((96,256),np.float32);L.floorimg((ph>>4)*.5,(ph&15)*.5,h*2*np.pi/128,a);o.append(np.hstack([a,img(h,ph)]))
Image.fromarray((np.vstack(o)*255).astype(np.uint8)).resize((1024,768),0).save('shots/floor.png')
