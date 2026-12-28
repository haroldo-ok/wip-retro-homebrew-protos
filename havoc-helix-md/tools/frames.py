"""render every circuit position to material-id frames"""
import sys,numpy as np;from track import *;from multiprocessing import Pool
def job(a):
    i,p=a;o,z=view(TS[i],p,i);return o,z[::2,::2].astype(np.float16)
TS=[Track(i) for i in range(3)]
if __name__=='__main__':
    with Pool(2) as pool:
        for i,T in enumerate(TS):
            r=pool.map(job,[(i,p) for p in range(T.N)],chunksize=16);np.save(f'../gen/ids{i}.npy',np.array([x[0] for x in r]));np.save(f'../gen/z{i}.npy',np.array([x[1] for x in r]));print(i,T.N,flush=True)
