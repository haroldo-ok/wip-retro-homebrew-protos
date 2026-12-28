"""stream.pkl + side tables -> res/*.bin"""
import numpy as np,pickle,struct,os
from track import *;import side,sky
from palfit import LV
R='../res/';w=lambda n,b:(open(R+n,'wb').write(b),print(n,len(b)))
def rgbw(l):return int(l[2])<<9|int(l[1])<<5|int(l[0])<<1
def planar(t):t=t.reshape(8,8);return bytes(int(t[y,x])<<4|int(t[y,x+1]) for y in range(8) for x in range(0,8,2))
if __name__=='__main__':
    ST=pickle.load(open('../gen/stream.pkl','rb'));PAL=pickle.load(open('../gen/pal.pkl','rb'));pairs=np.load('../gen/pairs.npy');D=np.load('../gen/dict.npy')
    b=bytearray();off=[];N=[]
    for r in ST:
        N.append(len(r))
        for f in r:off.append(len(b));b+=f
    w('stream.bin',bytes(b));w('foff.bin',struct.pack('>%dI'%len(off),*off))
    Ts=[Track(i) for i in range(3)];w('side.bin',b''.join(side.side(T,i,np.load(f'../gen/z{i}.npy',mmap_mode='r')) for i,T in enumerate(Ts)))
    e=bytearray()
    for d in D:
        for y in range(8):
            v=int(d)>>(56-8*y)&255
            for k in range(0,8,2):e.append((0xF0 if v>>(7-k)&1 else 0)|(0x0F if v>>(6-k)&1 else 0))
    w('dict.bin',bytes(e))
    w('pairs.bin',b''.join(struct.pack('>IIII',a*0x11111111,(a^c)*0x11111111,p<<13,0) for q in pairs for p,a,c in q.tolist()))
    libs=pickle.load(open('../gen/libs.pkl','rb'));NL=max(len(l[1]) for l in libs);w('lib.bin',b''.join(b''.join(planar(t) for t in l[0]).ljust(NL*32,b'\0') for l in libs))
    pal=[]
    for v in(0,3):
        for i in range(3):
            for k in(0,1):pal+=[0]+[rgbw(l) for l in PAL[i][0][k][:,v:v+3]]
    w('scenepal.bin',struct.pack('>%dH'%len(pal),*pal))
    T,M=sky.tiles();w('sky.bin',b''.join(planar(t) for t in T));w('skymap.bin',bytes(M))
    open('../src/scene.h','w').write('/* generated */\n#define SKY_TILES %d\n#define LIB_TILES %d\n#define SIDE_SZ 112\n#define TRK_LENS {%d,%d,%d}\n#define TRK_BASE {0,%d,%d}\n'%(len(T),NL,*N,N[0],N[0]+N[1]))
