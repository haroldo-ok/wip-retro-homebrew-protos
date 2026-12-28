import pickle,numpy as np,struct
from levels import *
import stages as ST
from sprites import SP,shot,hero,turned,ball
import screens as SC,math
from mesh import Mesh
res,D=pickle.load(open('gen/enc.pkl','rb'));spr=pickle.load(open('gen/spr.pkl','rb'));scr=pickle.load(open('gen/scr.pkl','rb'))
BK=16384;blob=bytearray();B0=2;holes=[]
def planar(t):
    o=bytearray()
    for r in np.asarray(t): 
        for p in range(4): o.append(int(sum(((int(v)>>p)&1)<<(7-i) for i,v in enumerate(r))))
    return bytes(o)
def put(b,align=1):
    b=bytes(b);assert len(b)<=BK
    for i,(p,n) in enumerate(holes):
        q=(p+align-1)//align*align
        if q+len(b)<=p+n:
            blob[q:q+len(b)]=b;holes[i]=(q+len(b),p+n-q-len(b));return B0+q//BK,0x8000+q%BK
    if len(blob)%align: blob.extend(b'\0'*(align-len(blob)%align))
    if len(blob)%BK+len(b)>BK: holes.append((len(blob),BK-len(blob)%BK));blob.extend(b'\xff'*(BK-len(blob)%BK))
    p=len(blob);blob.extend(b);return B0+p//BK,0x8000+p%BK
h=[];H=h.append
def arr(ty,n,v): H(f'const {ty} {n}[]={{{",".join(map(str,v))}}};')
smspal=lambda S:[(i//16)|((i//4%4)<<2)|((i%4)<<4) for i in S]
H('typedef struct{unsigned char fb,fn;unsigned int fl,fnt;unsigned char bb,bn;unsigned int bl,bnt;}Step;')
H('typedef struct{unsigned char type,amp;int x,z,y;}Obj;')
# --- tile dictionary: bank=2+(id>>9)
for t in D: blob.extend(planar(t))
print('dict',len(blob)/2**20)
S0=100;HUDROW=3
def runs(ch,nt):
    o=bytearray();cells=[c for c in range(672) if ch[c]];i=0
    while i<len(cells):
        j=i
        while j+1<len(cells) and cells[j+1]//32==cells[i]//32 and cells[j+1]-cells[j]<=2: j+=1   # bridge 1-cell gaps
        a,b=cells[i],cells[j];ad=0x7800+(a+HUDROW*32)*2;o+=struct.pack('<BH',(b-a+1)*2,ad)
        for c in range(a,b+1): o+=struct.pack('<H',int(nt[c]))
        i=j+1
    return bytes(o+b'\0')

H('typedef struct{unsigned char k,b;unsigned int p;int x,z,y;}Snap;')
H('typedef struct{unsigned char sb;const Step*sp;unsigned char cb;const int*cp;unsigned char nst;unsigned char pal[16];}Strm;')
H('typedef struct{unsigned char type,world,strm;unsigned char gb;const unsigned char*gp;unsigned char ob;const Obj*op;unsigned char on,tot;Snap sn[2];}Lev;')
import os
LITE=int(os.environ.get('LITE','0'))
ON=[0,1,2,3,4,5] if not LITE else [0,3,4,5]
sm=[]
for i,r in enumerate(res):
    if i not in ON: sm.append('{0}');continue
    sl,nt=r['sl'].astype(int),r['nt'].astype(int);n=len(sl);st=[(0,)*8]
    for k in range(1,n):
        up=np.where(sl[k]!=sl[k-1])[0];ch=nt[k]!=nt[k-1]
        rec=lambda a,m:(b''.join(struct.pack('<HH',0x4000|((S0+s)*32),int(a[s])) for s in up),runs(ch,m))
        f,g=rec(sl[k],nt[k]);bk,p=put(f+g);f2,g2=rec(sl[k-1],nt[k-1]);bb,q=put(f2+g2)
        st.append((bk,len(up),p,p+len(f),bb,len(up),q,q+len(f2)))
    sb,sp=put(b''.join(struct.pack('<BBHHBBHH',*s) for s in st))
    cp=campath(LV[i]) if i<3 else np.array([(0,CAMH,0)]);cb,cpt=put(b''.join(struct.pack('<hh',int(round(c[0]*256)),int(round(c[1]*256))) for c in cp))
    sm.append('{%d,(const Step*)%d,%d,(const int*)%d,%d,{%s}}'%(sb,sp,cb,cpt,n,','.join(map(str,smspal(r['S'])))))
H('const Strm strms[]={'+',\n'.join(sm)+'};')
def snap(i,k):
    r=res[i];return (k,*put(np.concatenate([r['sl'][k],r['nt'][k]]).astype('<u2').tobytes()))
def objs(ob):
    ob=sorted(ob,key=lambda o:o[3]);assert len(ob)<=110,len(ob);b,p=put(b''.join(struct.pack('<BBhhh',*o) for o in ob)) if ob else (2,0x8000);return b,p,len(ob),sum(o[0] in(E,U,G) for o in ob)
def ampof(t,a): return int(a) if t==ST.JET else int(a*64) if t==ST.HAM else int(a*32) if t in(B,X,J) else 0
def corridor(ty,w,i,L_,z0,co):
    lan=[o for o in L_['obj'] if o[0]==C][0]
    fl=lambda x,z:next((p[4] for p in L_['plat'] if p[0]<=z<p[1] and abs(x-p[2])<=p[3]/2),None)
    cx=[p for p in L_['plat'] if p[0]<=lan[2]<=p[1]][0][2];s=[]
    zs0=[p for p in L_['plat'] if p[0]<=z0<=p[1]][0]
    for x,z in((zs0[2],z0),(cx,lan[2])):
        assert fl(x,z) is not None,(ty,w,x,z);k=max(0,min(NSTEP-1,round((z-co)/STEP)));s.append((*snap(i,k),int(x*256),int(z*256),int(fl(x,z)*256)))
    grid=bytearray()
    for zi in range(200):
        for xi in range(32):
            y=fl((xi-16)*.25+.125,zi*.5+.25);grid.append(0 if y is None else int(y*16)+16)
    ob=[]
    for t,x,z,a in L_['obj']:
        near=min(L_['plat'],key=lambda p:0 if p[0]<=z<=p[1] else min(abs(z-p[0]),abs(z-p[1])));y=near[4]*256
        if t in(U,G,B,X,C,ST.JET): assert fl(x,z) is not None,('off floor',ty,w,t,x,z)
        if t==E:
            if a: q=min(L_['plat'],key=lambda p:abs(z-p[1]) if p[1]<=z+.6 else 99);y=max(y,q[4]*256)
            y+=60+a*20
        if t==W: y+=60
        ob.append((t,ampof(t,a),int(x*256),int(z*256),int(y)))
    return ty,w,i,put(grid),objs(ob),s
def boss(w):
    grid=bytearray()
    for zi in range(32): grid+=bytes([16]*32)
    s=(*snap(3+w,0),0,int(6.5*256),0);return 4,w,3+w,put(grid),objs([]),[s,s]
stg=[corridor(0,0,0,LV[0],7.2,HDZ),corridor(2,0,0,ST.CHASE1,90,8.3),boss(0)]
if LITE: stg+=[boss(1),boss(2)]
else: stg+=[corridor(0,1,1,LV[1],7.2,HDZ),corridor(3,1,1,ST.CART,7.2,HDZ),boss(1),corridor(0,2,2,LV[2],7.2,HDZ),corridor(2,2,2,ST.CHASE3,90,8.3),boss(2)]
names=['FROSTLIGHT RUN','RIMEBACK RAMPAGE','BOSS: RIMEBACK']+(['BOSS: GRAND COGLING','BOSS: QUEEN LUMINA'] if LITE else ['EMBER FOUNDRY','CINDER CART','BOSS: GRAND COGLING','MOONCAP GROTTO','LUMINA IN PURSUIT','BOSS: QUEEN LUMINA'])
# version 2.0 stage numbers of the stages that remain (to convert old saves)
keep=[0,2,3,5,7] if LITE else [0,2,3,4,6,7,8,10,11];H(f'#define OLDN {8 if LITE else 12}');arr('unsigned char','okeep',keep)
H(f'#define NLEV {len(stg)}')
H('const Lev levs[]={'+',\n'.join('{%d,%d,%d,%d,(const unsigned char*)%d,%d,(const Obj*)%d,%d,%d,{%s}}'%(t,w,i,*g,*o,','.join('{%d,%d,%d,%d,%d,%d}'%x for x in s)) for t,w,i,g,o,s in stg)+'};')
H('const char*const lname[]={'+','.join(f'"{n}"' for n in names)+'};')
nd=pickle.load(open('gen/nodes.pkl','rb'));nd=nd if not LITE else [nd[i] for i in(0,1,2,5,8)]
arr('unsigned char','nodex',[max(10,min(240,n[0])) for n in nd]);arr('unsigned char','nodey',[n[1] for n in nd])
# --- sprites: 8x16 cells
def cells(im):
    o=b''
    for r in range(0,im.shape[0],16):
        for c in range(0,im.shape[1],8): o+=planar(im[r:r+8,c:c+8])+planar(im[r+8:r+16,c:c+8])
    return o
hv,holes[:]=holes[:],[];hp=[put(cells(f),512) for f in spr['H']];holes.extend(hv);hb=hp[0][0]
for i,(b,p) in enumerate(hp): assert (b-hb)*32+(p-0x8000)//512==i+(hp[0][1]-0x8000)//512
H(f'#define HERO_B {hb}\n#define HERO_O {(hp[0][1]-0x8000)//512}')
fd=[];base=[0]*15;num=[0]*15
def frame(c,r,im):
    im=im if im.shape[0]>=16 else np.vstack([np.zeros((16-im.shape[0],im.shape[1]),np.uint8),im]);b,p=put(cells(im),32);fd.append((b,c,r,p))
for t,(n,fr) in spr['O'].items():
    if t in(11,14): continue          # slabs and exits were only used by the removed stages
    base[t]=len(fd);num[t]=n
    for f in fr: frame(*f)
base[8]=len(fd);num[8]=4
for p in spr['puff']: frame(3,2,p)
bb=[[put(cells(im),32) for im in b] for b in spr['B']];cc=[[put(cells(im),32) for im in b] for b in spr['C']]
H('typedef struct{unsigned char b;const unsigned char*p;}Bf;');H('const Bf bfr[]={'+','.join('{%d,(const unsigned char*)%d}'%f for b in bb for f in b)+'};');H('const Bf cfr[]={'+','.join('{%d,(const unsigned char*)%d}'%f for b in cc for f in b)+'};')
H('typedef struct{unsigned char b,c,r;const unsigned char*p;}Fr;');fb,fp=put(b''.join(struct.pack('<BBBH',*f) for f in fd));H(f'#define FRS_B {fb}\n#define frs ((const Fr*){fp})')
arr('unsigned int','fbase',base);arr('unsigned char','fnum',num)
eb,ep=put(b''.join(cells(i) for e in spr['EM'] for i in e),256);H(f'#define EMB_B {eb}');arr('unsigned int','emb_p',[ep+256*k for k in range(4)])
# --- small fixed tiles: shadow(4) + HUD(16)
hud=[];md=''
import screens
for c in '0123456789': 
    im=np.full((8,8),1,np.uint8);rows=screens.FT[c].split()
    for y,rw in enumerate(rows):
        for x,b in enumerate(rw):
            if b=='1': im[y,x+1+(len(rw)==3)]=5 if y<4 else 4
    hud.append(im)
def icon(rows): return np.array([[int(c,16) for c in r] for r in rows],np.uint8)
hud.append(icon(['11111111','1117f111','117ff611','17fff761','16ff6771','11667711','11177111','11111111']))   # ember
hud.append(icon(['1e1111e1','1e2662e1','12322321','1e5ee5e1','1e1551e1','1555555 '.replace(' ','1'),'11511511','11155111']))  # brasa head
hud.append(icon(['11222211','12333321','26666662','23333332','26666662','12333321','11222211','11111111']))  # shell armour
hud.append(np.full((8,8),1,np.uint8))
hud.append(icon(['11111111','11111111','14111411','11414111','11141111','11414111','14111411','11111111']))
hud.append(icon(['11111111','11111111','11155111','11111111','11111111','11155111','11111111','11111111']))
art0=cells(spr['sh']);art1=b''.join(planar(t) for t in hud)
for nm,c0,c1 in(('gold',15,6),('silver',5,14),('bronze',9,10)):
    g=np.zeros((16,8),np.uint8)
    for y,q in enumerate(['11111111','1b1111b1','1bb11bb1','11bbbb11','11111111','11222211','12233221','12322321','12333321','12322221','12233221','11222211','11111111','00000000','00000000','00000000']):
        for x,v in enumerate(q): g[y,x]={'0':0,'1':1,'b':7,'2':c0,'3':c1}[v]
    hud.append(None);md+=','.join(map(str,cells(g)))+','
hud=[t for t in hud if t is not None];art2=bytes(int(v) for v in md.split(',') if v);ab,ap=put(art0+art1+art2,32);H(f'#define ART_B {ab}\n#define shtiles ((const unsigned char*){ap})\n#define hudtiles ((const unsigned char*){ap+len(art0)})\n#define medt ((const unsigned char*){ap+len(art0)+len(art1)})')
arr('unsigned char','spal',[r|g<<2|b<<4 for r,g,b in SP])
# --- screens
sc=[]
FC='ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:./!-+ '
if LITE: scr=[s if i not in(1,2,3) else None for i,s in enumerate(scr)]
for si,s in enumerate(scr):
    if s is None: sc.append(sc[0]);continue
    b=b''.join(planar(t) for t in s['tiles']);nt=np.asarray(s['nt'])
    if si>=6:
        wh=[i for i,v in enumerate(s['S']) if v==63][0];bk=[i for i,v in enumerate(s['S']) if v==0][0];ft=b''
        for c in FC:
            g=np.full((8,8),bk,np.uint8);rw=screens.FT[c].split()
            for y,q in enumerate(rw):
                for x,v in enumerate(q):
                    if v=='1': g[y,x+1+(5-len(q))//2]=wh
            ft+=planar(g)
        b=b'\0'*1024+b;assert len(b)<=392*32;b+=b'\0'*(392*32-len(b))+ft;nt=nt+32
    b+=b'\0'*(446*32-len(b));b+=nt.astype('<u2').tobytes()+bytes(smspal(s['S']));sc.append(put(b,16384)[0])
arr('unsigned char','scrb',sc)
import music
mb=b''.join(b for v in music.streams().values() for b in v);mbk,mp=put(mb);H(music.PER);H(f'#define MUS_B {mbk}')
for k,v in music.streams().items():
    q=[]
    for b in v: q.append(mp);mp+=len(b)
    H(f'const unsigned char*const mus_{k}[4]={{'+','.join(f'(const unsigned char*){x}' for x in q)+'};')
# --- projection
S8=[min(255,round(F*8/max(i/16,.1))) for i in range(400)];arr('unsigned char','stab',S8)
zs=(24,18.5,14.5,11.5,9.4,7.8,6.4,5.4);H('#define NSCR %d'%(1 if LITE else len(scr)))
arr('unsigned char','sctab',[min(range(8),key=lambda k:abs(math.log(max(i/4,.1)/zs[k]))) for i in range(100)])
arr('signed char','sintab',[round(127*math.sin(i*math.pi/32)) for i in range(64)])
H(f'#define NSTEP {NSTEP}\n#define STEPZ {int(STEP*256)}\n#define HORY {int(HOR)+24}')
open('gen/data.h','w').write('\n'.join(h)+'\n');open('gen/bank.bin','wb').write(blob);print('blob MB',len(blob)/2**20,'banks',len(blob)/BK+2)
