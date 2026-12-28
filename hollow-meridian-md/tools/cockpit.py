# executed inside build.py: cockpit overlay, fonts, effect tiles. Colour numbers are palette 2.
K=np.zeros((224,320),int);yy,xx=np.mgrid[0:224,0:320];chk=(xx+yy)%2
def grad(v,lo=1,seq=(1,2,3,4,5,6)):       # 0..1 -> metal shade with 1-step dither
    u=np.clip(v,0,.999)*(len(seq)-1);i=u.astype(int);b=np.tile(BAY,(56,80))+.47;i=np.minimum(i+((u-i)>b),len(seq)-1);return np.array(seq)[i]
# pillars with chamfered corners
wv=np.full(224,16);
for y in range(224): wv[y]=min(16+max(0,(16+22-y))+max(0,(y-(176-24)))*1,38) if 16<=y<176 else 16
col=grad(np.clip(.62-.045*np.minimum(xx,15)+.12*np.sin(yy*.05),0,1))
for y in range(16,176): K[y,:wv[y]]=col[y,:wv[y]];K[y,wv[y]-1]=1;K[y,wv[y]-2]=2;K[y,wv[y]-3]=5 if wv[y]>16 else 4
for y in range(40,170,32): K[y,1:14]=1;K[y+1,1:14]=5
for y in range(48,168,32):
    for a,b,c in((4,0,6),(5,0,5),(4,1,5),(5,1,3),(6,1,1),(5,2,1),(6,2,1)): K[y+b,a]=c
K[96:120,9:12]=1;K[97:119,10]=np.where(np.arange(22)%4<3,14,1)      # light strip
K[16:176,160:]=K[16:176,:160][:,::-1]
# top bar
K[0:16]=1;K[12]=2;K[13]=3;K[14]=5;K[15]=2
# dashboard
d=yy[176:]-176;K[176:]=grad(.52-.006*(yy-176)+.04*np.cos(xx*.09))[176:];K[176]=6;K[177]=5;K[178]=4;K[179]=2;K[223]=1
def recess(x0,x1,y0,y1):
    K[y0-2:y1+2,x0-2:x1+2]=2;K[y1+1,x0-2:x1+2]=5;K[y0-2:y1+2,x1+1]=5;K[y0-1:y1+1,x0-1:x1+1]=1;K[y0:y1,x0:x1]=1
recess(24,128,183,218);recess(192,296,183,218)
for x in(8,310): 
    for y in(186,212): K[y:y+3,x-1:x+2]=4;K[y,x-1:x+1]=6;K[y+2,x+1]=1
for x0 in(132,185): K[196:206,x0:x0+4]=np.where((np.arange(10)%3==0)[:,None],1,4)
R_=np.hypot(xx-159.5,yy-199.5);ring=(R_<25.5)&(yy>=176)
K[ring]=grad(.5+.45*((-(xx-159.5)-(yy-199.5))/35))[ring];K[(R_<23.2)&(yy>=176)]=1;disc=R_<22;K[disc]=12;K[disc&(R_<20)&(chk==0)&(R_>14)]=1
K[(abs(R_-21)<.5)|(abs(R_-14)<.5)|(abs(R_-7)<.5)]=13;K[disc&((xx==160)|(yy==200))]=13
w=disc&(abs(abs(xx-159.5)-(199.5-yy)*.93)<.7)&(yy<199);K[w]=14;K[198:202,158:162]=6;K[199:201,159:161]=14
u,mp=reduce_tiles(K,999);CK=put('pics',tiles(np.array(u).reshape(-1,8)).tobytes());CKN=len(u)
arr('u16','cock_map',[t|(f&1)<<11|(f>>1)<<12|2<<13|0x8000 for t,f in mp],40)
# fonts
CH=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.!:/%>";EXT={'-':[8,8,8,8,8],'.':[0,96,96,0,0],'!':[0,95,95,0,0],':':[0,54,54,0,0],'/':[96,24,12,3,0],'%':[99,19,8,100,99],'>':[127,62,28,8,0]}
gl=lambda c:EXT[c] if c in EXT else S.glyph(c)
def small(c,cols):
    q=np.zeros((8,8),int)
    for cx,b in enumerate(gl(c)):
        for y in range(7):
            if b>>y&1: q[y,cx+1]=q[y,cx+2 if cx+2<8 else 7]=cols[y]
    k=q>0;s=np.zeros_like(k);s[1:,1:]|=k[:-1,:-1];s[1:]|=k[:-1];s[:,1:]|=k[:,:-1];q[s&~k]=1;return q
FNT=b''.join(tiles(small(c,cl)).tobytes() for cl in([6,6,6,5,5,5,4],[11,11,10,10,9,9,8]) for c in CH)
def big(c):
    q=np.zeros((16,16),int);g=gl(c)
    for cx,b in enumerate(g):
        for y in range(7):
            if b>>y&1:
                for a in range(2): q[1+y*2+a,2+cx*2+(0):2+cx*2+3]=[6,11,11,11,10,10,10,10,9,9,9,9,8,8][y*2+a]
    k=q>0;s=np.zeros_like(k)
    for a,b in((1,1),(1,0),(0,1),(1,2),(2,1)): s[a:,b:]|=k[:16-a,:16-b]
    s|=np.roll(k,-1,1);q[s&~k]=1;return q
BIG=b''.join(tiles(big(c)).transpose(1,0,2).tobytes() for c in CH)      # column-major, also usable as 2x2 sprites
FNTO=put('pics',FNT);BIGO=put('pics',BIG)
# dynamic gauge tiles
G=[]
def gt(f): G.append(tiles(np.array([[f(x,y) for x in range(8)] for y in range(8)]))[0,0].tobytes())
def bar(n,cols,off): gt(lambda x,y:1 if y==7 or y==0 or x==7 and 0 else (cols[y-1] if x<n else off if (x+y)%2 else 1) if y<7 else 1)
gt(lambda x,y:1)                                                    # 0 black
gt(lambda x,y:1 if y in(0,7) or x==7 else [6,14,14,13,13,12][y-1]);gt(lambda x,y:1 if y in(0,7) or x==7 else 12 if (x+y)%2 else 1)   # 1,2 shield
gt(lambda x,y:1 if y in(0,7) or x==7 else [11,9,8,8,8,7][y-1])       # 3 shield low (red)
for n in range(9): bar(n,[11,10,10,9,9,8],7)                         # 4..12 thrust
for n in range(9): bar(n,[11,9,8,8,8,7],7)                           # 13..21 boss
gt(lambda x,y:1 if y in(0,7) or x in(0,7) else [9,8,8,8,7,7][y-1]);gt(lambda x,y:1 if y in(0,7) or x in(0,7) else 7 if (x+y)%2 else 1)   # 22,23 hostile pip
MI=["...66...","...88...","..6555..","..6554..","..6554..","..6554..",".88448..",".8.99.8."];HX=lambda c:1 if c=='.' else int(c)
gt(lambda x,y:HX(MI[y][x]));gt(lambda x,y:3 if MI[y][x]!='.' and (x+y)%2 else 1)                     # 24,25 missile
GAU=put('pics',b''.join(G));NG=len(G)
# effect sprites (tiles column-major)
fx=[];FXI={}
def sp(n,q): FXI[n]=sum(len(b)//32 for b in fx);fx.append(tiles(np.asarray(q)).transpose(1,0,2).tobytes())
def orb(w,r,cols):
    q=np.zeros((w,w),int)
    for y in range(w):
        for x in range(w):
            dd=np.hypot(x-(w-1)/2,y-(w-1)/2)/r
            for k,c in cols:
                if dd<=k and not(k==1 and (x+y)%2): q[y,x]=c
    return q
for nm,cl in(('SHOTP',[(1,13),(.8,14),(.5,6)]),('SHOTE',[(1,8),(.8,9),(.55,11),(.3,6)])):
    sp(nm+'0',orb(16,8,cl));sp(nm+'1',orb(16,5.2,cl));sp(nm+'2',orb(8,3.4,cl));sp(nm+'3',orb(8,2,cl[1:]))
def cross(c1,c2,lock):
    q=np.zeros((32,32),int)
    for sx in(0,1):
        for sy in(0,1):
            t=np.zeros((16,16),int);a=3 if lock else 1
            t[a:a+2,a:a+8]=c1;t[a:a+8,a:a+2]=c1;t[a+2,a+2:a+8]=1;t[a+2:a+8,a+2]=1
            if lock: 
                for i in range(4): t[a+3+i,a+3+i]=c2
            t[15,11:15]=c2;t[11:15,15]=c2
            q[sy*16:sy*16+16,sx*16:sx*16+16]=t[::-1 if sy else 1,::-1 if sx else 1]
    return q
sp('CROSS',cross(14,6,0));sp('CROSSL',cross(8,11,1))
def dot(cs):
    q=np.zeros((8,8),int);n=len(cs)
    for y in range(n):
        for x in range(n): q[y,x]=int(cs[y][x],16)
    return q
sp('BLIPE',dot(["8b8","bbb","8b8"]));sp('BLIPC',dot(["e6","6e"]));sp('BLIPB',dot(["9bbb9","b888b","b868b","b888b","9bbb9"]));sp('BLIPS',dot(["b9","9b"]))
for i,cl in enumerate([[(1,10),(.6,6)],[(1,9),(.5,11)],[(1,8),(.5,9)],[(1,7)]]): sp('SPARK%d'%i,orb(8,[3.2,2.6,2,1.2][i],cl) if i<3 else orb(8,1.2,cl))
for i in range(3): sp('SMOKE%d'%i,orb(16,[4,6,8][i],[(1,4),(.75,[5,4,3][i])] if i<2 else [(1,3)]))
q=np.zeros((8,8),int);q[3:5,3:5]=6;q[4,4]=5;sp('MOTE0',q);q=np.zeros((8,8),int);q[3,3]=5;sp('MOTE1',q)
A=np.zeros((16,16),int)
for i in range(8): A[7-i:9+i,3+i]=8 if i<7 else 7
for i in range(1,6): A[8-i:8+i,4+i]=[0,11,10,9,9,8][i]
sp('ARROW',A)
gs=[]
for i,(rc,fl) in enumerate(((0,0),(.55,1.0),(.25,.55))):
    o=render(M.gun(rc,fl),cyl(-32,40,64,32,4,FO),(0,0,0),16,sun=(-.45,-.4,.8),amb=(.35,.35,.4));a=o[...,3];q=quant(o[...,:3]/np.maximum(a[...,None],1e-3),vpal,.06,vidx);q[a<.45]=0;gs.append(q)
    FXI['GUN%d'%i]=sum(len(b)//32 for b in fx);fx+= [tiles(q[:,x:x+32]).transpose(1,0,2).tobytes() for x in(0,32)]
FXO=put('pics',b''.join(fx));NFX=sum(len(b)//32 for b in fx)
H.append(f'#define CK_OFF {CK}\n#define CK_N {CKN}\n#define FONT_OFF {FNTO}\n#define NCH {len(CH)}\n#define BIG_OFF {BIGO}\n#define GAUGE_OFF {GAU}\n#define GAUGE_N {NG}\n#define FX_OFF {FXO}\n#define FX_N {NFX}\n#define FX_GUNS {FXI["GUN0"]}')
for k_,v_ in FXI.items(): H.append(f'#define FX_{k_} {v_}')
log('cockpit tiles',CKN,'fx',NFX,'gun at',FXI['GUN0'])
VV=np.array(VP)/7.;im=np.concatenate(gs,1);prevK=np.array(VP)/7.;prevK[0]=(.35,.3,.45);save(prevK[K],'cockpit.png');save(prevK[im],'gun.png',4)
FI=np.concatenate([small(c,[6,6,6,5,5,5,4]) for c in CH[:22]],1);save(prevK[np.concatenate([np.pad(FI,((0,0),(0,176*2-FI.shape[1]))),np.concatenate([big(c) for c in CH[:22]],1)])],'font.png',3)
