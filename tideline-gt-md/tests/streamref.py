"""replays the encoder's own symbols on the PC and compares the map with a console RAM dump: streamref.py <stage> <ram>..."""
import sys;sys.path.insert(0,'tests')
import numpy as np
from ram import *
S_=syms()
B=np.fromfile('gen/sym.bin','<i4');CW=44
kinds=open('gen/kinds.bin','rb').read()
def step(p,m,s,first=False):
    def g(c):
        nonlocal p
        v=int(B[p]);p+=1;assert v>>16==c,(v>>16,c);return v&65535
    n=g(8);n|=g(8)<<8 if first else 0;sl=-1;new=[]
    for _ in range(n):
        k=kinds[s*256+g(0)];st=g(1);sl=sl+st if st else g(9)
        if k&2:g(3);g(4)
        else:g(2)
        new.append(sl|(0x4000 if k&0x80 else 0))
    c=k=last=0
    while 1:
        b=g(6)
        if b==0:break
        if b<0x40:c+=b;continue
        r=1
        if b<0x50:last=b&15|0x4000
        elif b<0x60:last=b&15
        elif b<0x80:r=(b&31)+1
        elif b<0xc0:
            for _ in range((b&15)+1):last=new[k]|(b&0x30)<<7;k+=1;m[c]=last;c+=1
            continue
        else:last=(b&0x30)<<7|(b&8)<<11|(b&7)<<8|g(7)
        for _ in range(r):m[c]=last;c+=1
    assert k==n,(k,n);return p
if __name__=='__main__':
    s=int(sys.argv[1]);clip=[list(map(int,l.split())) for l in open('gen/clips.txt')][s]
    for f in sys.argv[2:]:
        d=rd(f,'disp',2);sd=rd(f,'dside',1);m=[0]*(28*CW);p=clip[1];M=clip[0]
        for i in range(d+1):
            if i==M and sd:p=clip[2 if sd>127 else 3]
            p=step(p,m,s,i==0)
        b=open(f,'rb').read();a=S_['map']&0xFFFF;q=[b[(a+(i//CW*64+i%CW)*2)^1]<<8|b[(a+(i//CW*64+i%CW)*2+1)^1] for i in range(28*CW)]
        bad=[i for i in range(28*CW) if q[i]!=m[i]];print(f,'step',d,'side',sd,'different cells',len(bad),[(i,hex(m[i]),hex(q[i])) for i in bad[:6]])
