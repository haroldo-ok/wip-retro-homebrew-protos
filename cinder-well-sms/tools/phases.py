"""settling cost: records after the last real frame of each clip, and records per idle exit"""
import re,numpy as np
t=open('src/video_data.c').read();S=open('build/streams.bin','rb').read()
C=re.findall(r'\{(\d+),0x([0-9A-F]+),(\d+)\}, /\*(\w[^*]*)\*/',t)
def walk(b,a,n):
    p=(int(b)-8)*16384+(int(a,16)&16383);o=[]
    for _ in range(int(n)):
        if S[p]==255:p=(p//16384+1)*16384
        h=S[p];p+=2;u=0
        while S[p]:k=S[p]&127;u+=k;p+=4+k
        p+=1;c=0
        while S[p]!=255:k=S[p+1]&127;c+=k;p+=2+k
        p+=1;o.append((h,u,c))
    return o
def cost(r):return sum(max(1,1+(u-1)//34) for h,u,c in r)
A=[];X=[];V=[]
for b,a,n,name in C:
    r=walk(b,a,n)
    if '_x' in name:X.append((cost(r),name))
    elif not name.endswith('snap') and not name.endswith('idle'):
        t=[x for x in r if x[0]==1]
        if t:A.append((cost(t),name));V.append((cost(t[:1]),name))
for n,L in(('  picture correct',V),('after an action',A),('leaving idle',X)):
    v=[x[0] for x in L];print(n,'vblanks: mean %.1f median %d p90 %d max'%(np.mean(v),np.median(v),np.percentile(v,90)),max(L))
