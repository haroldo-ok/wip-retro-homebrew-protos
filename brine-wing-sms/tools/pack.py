import sys,random,math; sys.path.insert(0,'tools')
from art import *; import music
STOP=496; ROWS=524; BANK=16384
banks={}; H=[]; TB=96; BB=176
def d(n,v): H.append('#define %s %s'%(n,v))
import more
ART=[0,1,3,4,5,2,6]            # art set used by each sea, in play order
NST=7; B_COM=2+NST*6; B_SC=B_COM+1; B_MUS=B_SC+7
_P={0:(16,42),1:(18,42),2:(16,42),3:(18,38),4:(16,42),5:(17,43),6:(16,42)}; _E={0:42,1:28,2:32,3:32,4:38,5:31,6:34}
PODS=[_P[a] for a in ART]; EYES=[_E[a] for a in ART]; ESET=[]
cdata=[]; EXT=bytearray(); STO=[]
def corr_noise(R,w,h,s):
    g=[[R.random() for _ in range(w//s+3)] for _ in range(h//s+3)]
    f=lambda t:t*t*(3-2*t)
    o=np.zeros((h,w))
    for y in range(h):
        for x in range(w):
            i,j=y//s,x//s; u,v=f((y%s)/s),f((x%s)/s)
            o[y][x]=(g[i][j]*(1-v)+g[i][j+1]*v)*(1-u)+(g[i+1][j]*(1-v)+g[i+1][j+1]*v)*u
    return o
solidmaps=[]
for S in range(NST):
    L=ART[S]; R=random.Random(100+L)
    T=[];idx={}
    def add(a,base,lim):
        b=tile(a)
        if b in idx: return idx[b]
        T.append(b); idx[b]=base+len(T)-1; assert idx[b]<lim,(L,'tiles',idx[b]); return idx[b]
    WL=[add(wall()[y*8:y*8+8,x*8:x*8+8],TB,BB) for y in(0,1) for x in(0,1)]; assert WL==[96,97,98,99],WL
    CA=[add(cache(L)[y*8:y*8+8,x*8:x*8+8],TB,BB) for y in(0,1) for x in(0,1)]
    fill=np.zeros((4,4),int); tx=tex(L)
    for y in range(4):
        for x in range(4): fill[y][x]=add(tx[y*8:y*8+8,x*8:x*8+8],TB,BB)
    ed={}
    for c in range(1,15):
        for v in range(2): ed[c,v]=add(edge(L,((c>>3)&1,(c>>2)&1,(c>>1)&1,c&1),v),TB,BB)
    dec=[]
    for k in range(2):
        a=deco(L,k); dec.append([add(a[y*8:y*8+8,x*8:x*8+8],TB,BB) for y in(0,1) for x in(0,1)])
    nt=len(T)
    # corners, level row 0 = first seen (bottom). cor[n][c] is the TOP corner line of level row n-1 / bottom line of row n
    if L not in more.RECT:
        n=corr_noise(R,26,ROWS+2,7)*.6+corr_noise(R,26,ROWS+2,4)*.4
        cor=np.zeros((ROWS+2,25),bool)
        for r in range(ROWS+2):
            for c in range(25):
                e=abs(c-12)/12; prof=.60-(.17*e if L==0 else -.05*e if L==5 else .10*e)+{0:.075,1:.02,3:.045,5:.0,6:.03}[L]
                prof+=.05*math.sin(r/19.0)
                cor[r][c]=n[r][c]>prof
    else:
        cor=np.zeros((ROWS+2,25),bool); r=8
        while r<ROWS:
            k=R.randrange(5); h=R.choice([4,6,8])
            if k==0: spans=[(0,24)]; h=2
            elif k==1: spans=[(0,R.choice([4,6]))]+[(24-R.choice([4,6]),24)]
            elif k==2: a=R.randrange(3,12); spans=[(a,a+R.choice([6,8]))]
            elif k==3: spans=[(2,6),(18,22)]
            else: spans=[(9,15)]
            for a,b in spans: cor[r:r+h+1,a:b+1]=True
            if R.random()<.5:
                m=R.choice([4,12,20]); cor[r+h:r+h+5,m-1:m+2]=True
            r+=h+R.choice([4,5,6])
    cor[:6]=False; cor[478:]=False
    # fast current: from FS to FE the sea runs at double speed; from sea 2 on it is a winding gap between spiked walls
    FS=[288,296,280,304,288,296,272][S]; FE=FS+[40,48,56,48,64,64,80][S]; gaps={}; g=8
    if S:
        for q in range(FS+8,FE-2,4):
            gaps[q]=g; w_=9 if S<4 else 8
            for n_ in range(q,q+4): cor[n_+1,:g]=True; cor[n_+1,g+1:g+w_]=False; cor[n_+1,g+w_:]=True
            g=max(3,min(14,g+R.choice([-2,0,2,2,-2])))
    M=np.zeros((ROWS,24),int); solid=np.zeros((ROWS,24),bool)
    for n in range(ROWS):
        vr=(23-n)%28
        for c in range(24):
            b0=cor[n]; t0=cor[n+1]
            code=int(t0[c])<<3|int(t0[c+1])<<2|int(b0[c])<<1|int(b0[c+1])
            if code==0: M[n][c]=16+(c%4)*4+vr%4
            elif code==15: M[n][c]=fill[(23-n)%4][c%4]; solid[n][c]=True
            else: M[n][c]=ed[code,R.randrange(2)]
    for q,g in gaps.items():
        for n_ in(q,q+2):
            for x_ in(g-2,g+w_):
                x_=max(0,min(22,x_)); M[n_+1][x_],M[n_+1][x_+1],M[n_][x_],M[n_][x_+1]=WL; solid[n_-1:n_+3,max(0,x_-1):x_+3]=False
    spots=[]
    for n in range(8,470):
        for c in range(1,22):
            if solid[n:n+2,c:c+2].all() and R.random()<.16:
                if all(abs(n-a)>5 or abs(c-b)>3 for a,b in spots): spots.append((n,c))
    tur=[]; caches=[]; free=[p for p in spots if p[0]>60 and not FS-4<=p[0]<=FE+4]
    for want in(110,235,400):          # three caches a sea, spread out
        p=min(free,key=lambda p:abs(p[0]-want)); free.remove(p); spots.remove(p); caches.append(p); n,c=p
        M[n+1][c],M[n+1][c+1],M[n][c],M[n][c+1]=CA
    spots=[p for p in spots if not(gaps and FS<=p[0]<=FE)]
    for i,(n,c) in enumerate(spots):
        k=dec[R.randrange(2)]
        if i%3==0 and n>40: tur.append((n,c))
        else:
            M[n+1][c],M[n+1][c+1],M[n][c],M[n][c+1]=k
    # boss tiles
    A=boss(L); T+= [b'\0'*32]*(BB-TB-len(T)); idx={}
    for a in A: a[0:2]=1   # clear outline wrap-around
    def cells(a): 
        o={}
        for y in range(8):
            for x in range(8):
                t=a[y*8:y*8+8,x*8:x*8+8]
                if (t==1).all(): o[x,y]=None
                else: o[x,y]=add(t,TB,256)
        return o
    C=[cells(a) for a in A]
    nb=len(T)-(BB-TB)
    for y in range(8):
        n=STOP+23-(y+1)
        for x in range(16):
            t=C[0][min(x,15-x),y]
            if t is not None: M[n][4+x]=t
    def stamp(i,j,side):       # cell index in the 16x8 boss map, tile (0 = water), flip
        o=[]
        for (x,y),t in sorted(C[j].items()):
            if t!=C[i][x,y]:
                for m in(0,1):
                    if side is None or side==m: o+=[y*16+(x if not m else 15-x),t if t is not None else 0,2*m]
        return bytes(o+[0xff])
    st=[stamp(0,1,None),stamp(1,2,0),stamp(1,2,1),stamp(1,0,None),stamp(2,1,0),stamp(2,1,1)]
    # waves
    J,DF,UR,BA,CR,NA,LF,GR,SH,EE,MI,PU,GL,VA,CACHE,RELIC=range(16); ev=[]; MB=176
    def w(t,ty,x,dx=0,n=1,dl=10): ev.append((t,ty,x,dx,n,dl))
    pool=[[(LF,1),(DF,1),(J,1),(CR,.5),(NA,.4)],
          [(CR,1),(UR,.8),(DF,1),(NA,.8),(LF,.7),(J,.4)],
          [(SH,1.4),(EE,.8),(J,.8),(NA,.7),(DF,.6)],
          [(MI,1.5),(EE,1),(CR,.8),(UR,.6),(VA,.6)],
          [(PU,1.1),(GL,1.3),(J,.7),(LF,.7),(UR,.4)],
          [(GR,1.2),(NA,1),(UR,.7),(CR,1),(DF,1),(LF,.7),(VA,.4)],
          [(VA,.9),(GL,.8),(EE,1),(PU,.8),(GR,.8),(SH,.8),(MI,.7)]][S]
    extra=[[J,LF],[DF,CR],[SH],[MI],[GL],[GR],[EE,GR]][S]      # called in by the boss
    es=sorted({p[0] for p in pool}|set(extra)|{BA}|({DF} if S else set())); assert len(es)<=9; ESET.append(es+[255]*(9-len(es)))
    t=14; i=0; last=None
    while t<455:
        ty=R.choices([p[0] for p in pool],[p[1] for p in pool])[0]
        if ty==last: continue
        last=ty
        if t<40 and S==0: ty=[J,LF][i%2]
        x=R.randrange(16,144)
        if ty==J: w(t,J,24,36,4,12+R.randrange(10))
        elif ty==LF: w(t,LF,R.choice([48,88,128]),0,5+min(2,S//2),14)
        elif ty==DF: q=R.choice([-1,1]); w(t,DF,88-q*64,q*32,5,9)
        elif ty==UR: w(t,UR,40,48,2+(S>1),30)
        elif ty==CR: w(t,CR,8 if i%2 else 168,0,3+(S>0),22)
        elif ty==NA: w(t,NA,32,112,2,16)
        elif ty==GR: w(t,GR,30,40,4,18)
        elif ty==SH: q=R.choice([-1,1]); w(t,SH,88-q*60,q*30,5,13)
        elif ty==EE: w(t,EE,8 if i%2 else 168,0,3+(S>3),20)
        elif ty==MI: w(t,MI,R.randrange(8,40),R.choice([44,50]),3,18)
        elif ty==PU: w(t,PU,36,104,2,24)
        elif ty==GL: w(t,GL,R.randrange(30,60),40,3,16)
        elif ty==VA: w(t,VA,R.choice([40,88,130]),0,1,10)
        if S>0 and i%4==3: w(t+5,DF,x,0,3,16)
        i+=1; t+=[17,16,15,14,14,13,13][S]+R.randrange(5)-(t//150)
    ev=[e for e in ev if not(MB-2<e[0]<MB+62) and not(FS-26<e[0]<FE-10)]      # room for the mid-boss and the current
    ev.append((MB+2,31,0,0,1,1)); ev.append((FS,30,2,0,1,1)); ev.append((FE,30,1,0,1,1))
    for q,g in gaps.items(): ev.append((q-20,32,g*8+(w_-2)*4,0,1,1))
    if not gaps:
        for q in range(FS,FE-6,3): ev.append((q,32,int(88+50*math.sin(q*.35)),0,1,1))
    for k_,(n,c) in enumerate(caches): ev.append((n-24,RELIC if k_==2 and S in(2,4) else CACHE,c*8,0,1,1))
    for n,c in tur: ev.append((max(0,n-24),BA,c*8,0,1,1))
    ev.sort(key=lambda e:e[0]); wb=b''
    for e in ev: wb+=bytes([e[0]&255,e[0]>>8,e[1],e[2],e[3]&255,e[4],e[5]])
    wb+=b'\xff\xff\xff\xff\xff\xff\xff'
    print('sea',S+1,'art',L,'terrain',nt,'boss',nb,'events',len(ev),'turrets',len(tur),'solid %.2f'%solid.mean())
    assert ROWS*24==12576
    ph=phases(L,0); pb=phases(L,1); b=2+S*6
    banks[b],banks[b+1]=ph[:BANK],ph[BANK:]; banks[b+2],banks[b+3]=pb[:BANK],pb[BANK:]
    banks[b+4]=bytes(M.astype(np.uint8).tobytes())+wb
    pal=bytes(rgb(*c) for c in BGP[L])
    banks[b+5]=b''.join(T).ljust(5120,b'\0')+pal
    for q in st: STO.append(0x8000+len(EXT)); EXT+=q
    solidmaps.append(M)
def spr32(a): return b''.join(tile(a[y*16+v*8:y*16+v*8+8,x*8:x*8+8]) for y in(0,1) for x in range(4) for v in(0,1))
d('A_MID','(0x8000+%d)'%len(EXT))
for k in range(7): EXT+=spr32(mid(k))
d('A_FIRE','(0x8000+%d)'%len(EXT)); EXT+=spr32(fireball())
B_BOSS,B_MENU,B_EXT=59,60,61; d('B_BOSS',B_BOSS); d('B_MENU',B_MENU); d('B_EXT',B_EXT); banks[B_EXT]=bytes(EXT); print('ext bank',len(EXT))
# common bank
S,N=sprites(); sp=b''.join(tile(a[:8])+tile(a[8:]) for a in S); FIX=len(sp); assert FIX//32+72+16<=192,FIX//32; d('SP_MID',FIX//32+72); d('SP_FOE',FIX//32); d('FIX_SZ',FIX); fo=b''.join(tile(f[y*8:y*8+8,x*8:x*8+8]) for e in enemies()+more.foes() for f in e for x in(0,1) for y in(0,1))
for k,v in N.items(): d('SP_'+k,v)
ft=b''.join(tile(a) for a in font()[0])
hud=[np.zeros((8,8),int) for _ in range(16)]
def cell(k,c1,c2,h0=1,h1=7):
    hud[k][h0:h1,0:7]=c1; hud[k][h0,0:7]=c2
cell(1,12,15);cell(3,13,14);cell(6,14,15,2,6)
for k in(2,7): hud[k][5:6,0:7]=12
hud[4][1:7,1:7]=13; hud[4][2:6,2:6]=15; hud[4][3:5,3:5]=13
hud[5][:,5]=12; hud[5][:,6]=15; hud[5][:,7]=12
hud[8][0:8,0:8]=0; hud[8][3]=12; hud[8][4]=15; hud[8][5]=12
for k in range(4): hud[10+k][1:7,0:2*k+1]=14; hud[10+k][1,0:2*k+1]=15
for y in range(7): hud[9][y][1:1+min(y+1,7-y)+1]=14   # cursor
ht=b''.join(tile(a) for a in hud)
lg=logo(); lg=np.where(lg<0,1,lg); lt=[];li={};lm=[]
for y in range(5):
    for x in range(32):
        a=lg[y*8:y*8+8,x*8:x*8+8]
        if (a==1).all(): lm.append(0); continue
        b=tile(a)
        if b not in li: li[b]=TB+len(lt); lt.append(b)
        lm.append(li[b])
assert len(lt)<=160
print('sprites',len(sp),'logo tiles',len(lt))
c=sp; d('A_SPR','0x8000'); d('A_FOE','(0x8000+%d)'%len(c)); c+=fo; d('A_FONT','(0x8000+%d)'%len(c)); c+=ft; d('A_HUD','(0x8000+%d)'%len(c)); c+=ht
d('A_LOGOMAP','(0x8000+%d)'%len(c)); c+=bytes(lm); d('A_LOGO','(0x8000+%d)'%len(c)); d('LOGO_SZ',len(lt)*32); c+=b''.join(lt)
d('A_SPAL','(0x8000+%d)'%len(c)); c+=bytes(rgb(*x) for x in SPR); assert len(c)<=BANK,len(c); banks[B_COM]=c; d('B_COMMON',B_COM); d('B_SCENE',B_SC); d('NSTAGE',NST)
# story scenes: tiles | 448 map words | palette, dim light colour | 4 text lines x 31
STORY=[["OSSA WAS A DRY MOON ONCE.","ITS PEOPLE BUILT GREAT ENGINES","TO CALL A SEA DOWN TO IT.","THE SEA CAME, AND KEPT COMING."],
 ["THE ENGINES SANK WITH THEIR","MAKERS AND SLEPT FOR AN AGE.","TONIGHT, ONE BY ONE,","THEY HAVE OPENED THEIR EYES."],
 ["TIDEHOLD IS THE LAST TOWN","ABOVE THE WATER. EACH TIDE","CLIMBS A LITTLE HIGHER.","THERE WILL NOT BE MANY MORE."],
 ["ONE CRAFT CAN DIVE THAT DEEP.","SHE IS CALLED THE BRINEWING.","SEVEN SEAS LIE BELOW YOU.","GOOD LUCK, PILOT."],
 ["THE STILLHEART CRACKS.","ACROSS THE MOON, EVERY ENGINE","DRAWS ONE LAST BREATH","AND LETS THE WATER GO."],
 ["BY MORNING THE TOWERS OF OSSA","STAND IN SUNLIGHT AGAIN.","IN TIDEHOLD THEY RING THE","BELLS AND WATCH THE SKY."],
 ["THE SEAS THAT STAYED ARE CALM.","THINGS HAVE STARTED TO GROW.","AND SOMETIMES, AT DUSK,","A MANTA CROSSES THE MOON."]]
for n in range(7):
    tl,mp,pal,dim,_=more.pack_scene(n); b=b''.join(tile(t) for t in tl); mw=b''.join(bytes([v&255,v>>8]) for v in [(96+i) if i<160 else (274+i-160) for i in mp])
    b=b.ljust(11264,b'\0')+mw+bytes(rgb(*x) for x in pal)+bytes([rgb(*dim)]); 
    for l in STORY[n]: assert len(l)<=30,l; b+=l.encode().ljust(31,b'\0')
    banks[B_SC+n]=b
# music
b=B_MUS; cur=b''
for k,v in music.songs().items():
    assert len(v)<=BANK
    if len(cur)+len(v)>BANK: banks[b]=cur; b+=1; cur=b''
    d('MUS_%s_B'%k,b); d('MUS_%s_A'%k,'(0x8000+%d)'%len(cur)); cur+=v; print('song',k,len(v),'bank',b)
banks[b]=cur; assert b<59,b; print('last bank',b)
d('BOSS_STOP',STOP*8)
C=[('unsigned char','SFX_'+k,'[]',list(v)) for k,v in music.sfx().items()]
C+=[('signed char','SIN64','[64]',[round(127*math.sin(i*math.pi/32)) for i in range(64)]),('unsigned char','ESET','[63]',sum(ESET,[])),
 ('unsigned char','PODX','[7]',[p[0] for p in PODS]),('unsigned char','PODY','[7]',[p[1]+8 for p in PODS]),('unsigned char','EYEY','[7]',[e+8 for e in EYES]),('unsigned int','STO','[42]',STO)]
open('src/data.h','w').write('\n'.join(H)+'\n'+''.join('extern const %s %s%s;\n'%(t,n,q) for t,n,q,_ in C))
open('src/data_c.h','w').write(''.join('const %s %s%s={%s};\n'%(t,n,q,','.join(map(str,v))) for t,n,q,v in C))
out=bytearray(b'\xff'*(BANK*64)); assert max(banks)<64
for k,v in banks.items(): assert len(v)<=BANK,(k,len(v)); out[k*BANK:k*BANK+len(v)]=v
open('out/banks.bin','wb').write(out[2*BANK:])
