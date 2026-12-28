"""sky plane: 64 rows; upright horizon at y=504, inverted at y=8, 160 px of dithered gradient each way. colours are PAL1 9(zenith)..15(horizon)"""
import numpy as np
B=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.
def plane():
    o=np.zeros((512,8),np.uint8)
    for y in range(512):
        d=min(abs(y-504),abs(y-8),abs(y+512-504));e=min(d/160.,1);v=6*(1-e**.72)          # 6 = horizon
        for x in range(8):o[y,x]=9+int(min(6,np.floor(v+B[y%4,x%4]*.98)))
    return o
def tiles():
    o=plane().reshape(64,64);T=[];M=[]
    for t in o:
        g=t.reshape(8,8)
        for k,q in enumerate(T):
            if (q==g).all():M.append(k);break
        else:M.append(len(T));T.append(g)
    return T,M
