import sys,pickle,struct,random;sys.path.insert(0,'tools')
from world import *;import sprites as S;from models import *;from music import songs,sfx;from title import title
import os;from encode import tiles,dist
import re
T,lv,(ist,ish)=pickle.load(open('gen/enc.pkl','rb'))
B=16384;banks=[]
def bank(b):assert len(b)<=B,len(b);banks.append(bytes(b)+bytes(B-len(b)));return len(banks)+1
pl=b''.join(planar(t) for f in S.player() for t in tall(f));BK_PL=bank(pl[:16384]);bank(pl[16384:])      # 32 frames per bank
sc=[b''.join(planar(t) for f in L for t in tall(f)) for L in(S.common(),S.extra(),S.top(),S.chase(),[S.px(['00000100','00000100','00001100','00001000','00001000','00011000','00010000','00010000','00110000','00100000'])*0+S.RAIN])]
sc=[x+bytes(-len(x)%128) for x in sc]
BK_SP=bank(b''.join(sc));H=[]
D=lambda n,v:H.append(f'#define {n} {v}')
D('BK_PL',BK_PL);D('BK_SP',BK_SP)
a=0x8000
for n,x in zip(('COM','EXT','TOP','CHS','RAI'),sc):D('SP_'+n,hex(a));D('N_'+n,len(x)//32);a+=len(x)
mb=[];ms=[];fs=[];m=bytearray();first=len(banks)+2
for x in songs():
    if len(m)+len(x)>B:bank(m);m=bytearray()
    ms.append(0x8000+len(m));mb.append(len(banks)+2);m+=x
bank(m);m=bytearray()
for x in sfx():fs.append(0x8000+len(m));m+=x
D('BK_SFX',bank(m))
def spawns(l):
    """hand-shaped wave mix; density rises by mission"""
    r=random.Random(177+l);top=[];q=6;last=None;pw=0
    while q<118:
        k=r.choice([v for v in((0,1,2,0,2) if q<30 else (0,1,2,2,4,5)) if v!=last]);last=k
        if k==0:
            x=r.choice((70,110,150,186));s=r.choice((0,1))
            for j in range(3+(l>1)):top.append((q+j*3,0,x,s))
            q+=17-l
        elif k==1:
            for x in((66,190) if r.random()<.5 else (96,160)):top.append((q,1,x,0))
            q+=11-l
        elif k==2:top.append((q,2,r.choice((100,120,140,156)),0));q+=10-l
        elif k==4:
            top.append((q,2,r.choice((100,112)),0));top.append((q+4,1,r.choice((150,180)),0));q+=14-l
        else:
            if pw<3:top.append((q,3,r.choice((96,128,160)),0));pw+=1;q+=22-l
    if pw==0:top.append((60,3,128,0))
    ch=[];q=24;n=N_C[l]+18;end=(n-34) if l!=3 else N_T+112;last=None
    while q<end:
        k=r.choice([v for v in range(4) if v!=last]);last=k
        if k==0:
            y=r.choice((108,122,136))
            for j,x in enumerate((88,128,168)):ch.append((q+j*3,0,x,y))
            q+=27-l*2
        elif k==1:ch+=[(q,1,r.randrange(84,172),r.randrange(100,146)),(q+6,1,r.randrange(84,172),r.randrange(100,146))];q+=18-l
        elif k==2:ch+=[(q,0,96,115),(q+2,0,160,135),(q+9,1,128,125)];q+=25-l*2
        else:ch+=[(q,3,72,140),(q,3,184,140)]+([(q+4,3,128,150)] if l else []);q+=26-l*2
    ch=[(a//2,b,c,d) for a,b,c,d in ch]
    t2=[(4,2,100,0),(6,2,150,0),(12,0,96,0),(15,0,96,0),(18,0,96,0),(22,3,128,0),(28,1,70,0),(28,1,186,0)]
    b=bytearray()
    for L in(top,ch,t2):
        for e in sorted(L):b+=bytes(e)
        b+=b'\xff\0\0\0'
    return b
inf=[]
for l,(st,n1,n2,(mk,m2,guns),tur,ob,c0) in enumerate(lv):
    A=b''.join(mk);bk=bank(A);(D('TOP1N',n1),D('TOP2N',len(m2)),D('TOPSTEP',TOPSTEP)) if l==0 else None
    b=bytearray(b''.join(m2));assert len(b)<=0x1000;b+=bytes(0x1000-len(b))
    for g in guns:
        g=[(i,x&255,y&255,z) for i,x,y,z in g]
        for e in (g+[(255,0,0,0)]*3)[:3]:b+=bytes(e)
    assert len(b)<=0x2000;b+=bytes(0x2000-len(b))+spawns(l);bank(b);inf.append([bk,n1,n2,len(st)-1,tur])
D('BK_LV',inf[0][0])
# title: own bank, 440 tiles
t=tiles(title());u,inv,cnt=np.unique(t,axis=0,return_inverse=True,return_counts=True);inv=inv.ravel()
V=np.array(PAL[0],np.float32)[u].reshape(len(u),192);DD=dist(V,V);alive=list(range(len(u)));mp=np.arange(len(u))
np.fill_diagonal(DD,1e9)
while len(alive)>440:
    A=DD[np.ix_(alive,alive)]*cnt[alive][:,None];i,j=divmod(int(A.argmin()),len(alive));i,j=alive[i],alive[j]
    mp[mp==i]=j;cnt[j]+=cnt[i];alive.remove(i)
ix={v:k for k,v in enumerate(alive)}
D('BK_TITLE',bank(b''.join(planar(u[i]) for i in alive)+b''.join(struct.pack('<H',ix[mp[i]]) for i in inv)));D('TITLE_MAP',hex(0x8000+440*32));
# step stream
cur=bytearray()
for l,(st,*_) in enumerate(lv):
    for k,s in enumerate(st):
        if len(cur)+len(s)+1>B:cur.append(255);bank(cur);cur=bytearray()
        if k==0:inf[l]+=[len(banks)+2,0x8000+len(cur)]
        cur+=s
for k,s in enumerate(ist):
    if len(cur)+len(s)+1>B:cur.append(255);bank(cur);cur=bytearray()
    if k==0:D('IN_BK',len(banks)+2);D('IN_PTR',hex(0x8000+len(cur)));D('IN_N',len(ist))
    cur+=s
bank(cur)
dt=b''.join(planar(x) for x in T);D('BK_DICT',len(banks)+2)
for i in range(0,len(dt),B):bank(dt[i:i+B])
open('gen/data.bin','wb').write(b''.join(banks))
c=['#include "data.h"']
ar=lambda ty,n,v:(H.append(f'extern const {ty} {n}[];'),c.append(f'const {ty} {n}[]={{{",".join(map(str,v))}}};'))
ar('unsigned int','mus',ms);ar('unsigned char','musbk',mb);ar('unsigned int','sfxs',fs)
ar('unsigned char','pals',[rgb(*q) for p in PAL for q in p]);ar('unsigned char','palf',[rgb(*(min(3,c+1) for c in q)) for p in PAL for q in p]);ar('unsigned char','spal',[rgb(*q) for q in SP])
ar('unsigned int','lv_n1',[i[1] for i in inf]);ar('unsigned int','lv_n2',[i[2]-i[1] for i in inf]);ar('unsigned int','lv_n3',[i[3] for i in inf]);ar('unsigned char','lv_bank',[i[5] for i in inf]);ar('unsigned int','lv_ptr',[i[6] for i in inf])
ar('unsigned char','lv_tx',[p[0] for i in inf for p in i[4]]);ar('unsigned char','lv_ty',[p[1] for i in inf for p in i[4]])
ar('unsigned char','scl',[min(255,round(128*200/max(100,z*8+4))) for z in range(128)])
sn=[round(64*math.sin(i*math.tau/64)) for i in range(64)]
ar('signed char','sn64',sn)
ar('unsigned char','in_s',[x[0] for x in ish]+[len(ist)]);ar('unsigned char','in_pal',[x[1] for x in ish]);ar('unsigned char','in_rain',[x[2] for x in ish])
ar('unsigned char','palh',[rgb(*(c//2 for c in q)) for p in PAL for q in p])
ch=' ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.!:'
f=[]
for x in ch:
    g=glyph(x);f+=[sum(int(v)<<(6-i) for i,v in enumerate(r)) for r in g]+[0]
ar('unsigned char','font',f)
open('gen/data.h','w').write('\n'.join(H)+'\n');open('gen/data.c','w').write('\n'.join(c)+'\n')
print('banks',len(banks)+2,'turrets',[i[4] for i in inf])
