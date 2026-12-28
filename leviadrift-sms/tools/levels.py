"""Original level layouts: six beasts, 224x22 tiles, built from hand-set parameters."""
import random, math
W,H=224,22
NAMES=["MURMUR THE ELDER","PALE HESPER","OLD BARNACLE","THORNBACK QUILL","THE HOLLOW TWINS","GRAND OSSUARY"]
# texture, seed, half height, wobble, rib sections, horn spacing, min gap rows, seals, pods, vents
P=[dict(tex=2,seed=21,hh=7,wob=1.5,ribs=[(78,98)],horn=19,gap=9,seals=6,shut=1,pods=18,vents=1),
   dict(tex=0,seed=34,hh=8,wob=1.5,ribs=[(48,68),(120,144)],horn=16,gap=8,seals=5,shut=3,pods=20,vents=2),
   dict(tex=1,seed=45,hh=8,wob=2,ribs=[(62,74),(112,126)],horn=14,gap=8,seals=6,shut=3,pods=22,vents=2),
   dict(tex=3,seed=58,hh=7,wob=2.5,ribs=[(40,60),(116,136)],horn=13,gap=8,seals=6,shut=4,pods=22,vents=3),
   dict(tex=0,seed=63,hh=9,wob=1,ribs=[(96,120)],horn=13,gap=8,seals=7,shut=5,pods=24,vents=3,twin=1),
   dict(tex=2,seed=77,hh=8,wob=2,ribs=[(36,52),(86,102),(142,158)],horn=12,gap=7,seals=7,shut=6,pods=24,vents=4)]
HAZN=[6,8,6,0,3,4]   # hazard spots per beast (beast 4's quills need none)
def make(n,ids,tileid):
    p=P[n]; rnd=random.Random(p['seed']); B=[[0]*H for _ in range(W)]
    x0,x1=18,W-18
    for c in range(x0,x1):
        cc=c//2*2; t=(cc-x0)/(x1-x0)
        head=min(1,math.sqrt(max(0,(cc-x0+3)/14))); tail=1 if t<.72 else max(.42,1-(t-.72)*2.6)
        if cc>=x1-14: tail=.75+(.25*((cc-(x1-14))/14))   # flukes / gate platform
        hh=p['hh']*head*tail+(p['wob']*math.sin(cc*.17+p['seed']) if .1<t<.9 else 0)
        mid=11; a=max(1,int(round(mid-hh))); b=min(H-1,int(round(mid+hh)))
        a-=a&1; b+=b&1
        for r in range(max(a,0),min(b,H)): B[c][r]=1
        if p.get('twin') and .12<t<.66 and not(.36<t<.44):
            for r in range(10,12): B[c][r]=0
        # side fins
        if c%46 in range(20,28) and n!=0:
            for r in list(range(0,3))+list(range(H-3,H)): 
                if (c%46-20)//2<=3: B[c][r]=B[c][r] or (1 if (r>=1 and r<H-1) else 0)
    ribzone=[any(a<=c<b for a,b in p['ribs']) for c in range(W)]
    M=[[0]*H for _ in range(W)]; free=[[False]*H for _ in range(W)]
    for a,b in p['ribs']:
        for c in range(a,b):
            for r in range(H): B[c][r]=0
    g=lambda c,r: 0<=c<W and 0<=r<H and B[c][r]
    for c in range(W):
        for r in range(H):
            if not B[c][r]: continue
            u,d,l,q=g(c,r-1),g(c,r+1),g(c-1,r),g(c+1,r)
            k=None
            if not u: k='ctl' if not l else 'ctr' if not q else f'top{c&1}'
            elif not d: k='cbl' if not l else 'cbr' if not q else f'bot{c&1}'
            elif not l: k='lef'
            elif not q: k='rig'
            elif not g(c-1,r-1): k='itl'
            elif not g(c+1,r-1): k='itr'
            elif not g(c-1,r+1): k='ibl'
            elif not g(c+1,r+1): k='ibr'
            else: k=f"tex{p['tex'] if (c//24+n)%3 else (p['tex']+1)%4}_{(r&1)*2+(c&1)}"; free[c][r]=True
            M[c][r]=k
    for a,b in p['ribs']:
        L=max(r for r in range(H) if B[a-1][r]); S=min(r for r in range(H) if B[a-1][r])
        for c in range(a,b):
            k=(c-a)%4
            for r in range(S,L+1):
                if k in(1,2): M[c][r]=f"rib{(r&1)*2+(k-1)}"
            for i,r in enumerate((10,11)): M[c][r]=f"spine{i*2+(c&1)}"
    occ=[[False]*H for _ in range(W)]
    def claim(c,r,w,h,m=0):
        for x in range(c-m,c+w+m):
            for y in range(r-m,r+h+m):
                if not(0<=x<W and 0<=y<H) or occ[x][y]: return False
        for x in range(c,c+w):
            for y in range(r,r+h):
                if not free[x][y]: return False
        return True
    def block(c,r,w,h):
        for x in range(c,c+w):
            for y in range(r,r+h): occ[x][y]=True
    # gate
    gc=W-30; gr=9
    for x in range(4):
        for y in range(4): M[gc+x][gr+y]=f"gatc{y*4+x}"; occ[gc+x][gr+y]=True
    for x in range(gc-6,gc+10):
        for y in range(H): occ[x][y]=True
    # horns
    c=34; side=0
    while c<W-42:
        cc=c//2*2
        rows=[r for r in range(1,H-1) if free[cc][r] and free[cc+1][r]]
        if len(rows)>=8:
            tot=len(rows); ln=max(4,min(H-p['gap']-2,tot-2, 4+rnd.randrange(2+n*2)))
            mode=side%3 if n else side%2
            if mode==0: spans=[(rows[0],ln)]
            elif mode==1: spans=[(rows[-1]-ln+1,ln)]
            else:
                l2=max(3,(tot-p['gap'])//2); spans=[(rows[0],l2),(rows[-1]-l2+1,l2)] if tot>p['gap']+5 else [(9,4)]
            for r0,l in spans:
                if claim(cc,r0,2,l):
                    for i in range(l):
                        k="hornend" if i==l-1 else "horncap" if i==0 else "hornmid"
                        for x in(0,1): M[cc+x][r0+i]=k+str(x)
                    block(cc,r0,2,l)
                    for i in range(1,l+1):    # cast shadow to the right/below
                        x,y=cc+2,r0+i
                        if y<H and free[x][y] and not occ[x][y]: M[x][y]=M[x][y].replace("tex","shd")
                    for x in(1,): 
                        y=r0+l
                        if y<H and free[cc+x][y]: M[cc+x][y]=M[cc+x][y].replace("tex","shd")
        side+=1; c+=p['horn']+rnd.randrange(3)
    lanes=[[False]*H for _ in range(W)]         # firing lanes to seals: vents must stay out
    def clear(c,r,d):                           # columns free of anything that stops a shot
        x=c-1 if d<0 else c+2; k=0
        while 0<=x<W and k<12 and not any(str(M[x][y])[:4] in('horn','vent') for y in(r,r+1)): x+=d; k+=1
        return k
    def scatter(name,count,lo=24,hi=W-38):
        done=0; pos=[]
        for i in range(20000):
            if done>=count: break
            seg=(hi-lo)/count; c=int(lo+done*seg+rnd.random()*seg)//2*2 if i%80<60 else rnd.randrange(lo,hi)//2*2; r=rnd.randrange(1,10)*2
            if name in('seal','shut'):          # every seal: 11+ clear columns on one side, 8+ on the other
                L,Q=clear(c,r,-1),clear(c,r,1)
                if max(L,Q)<11 or min(L,Q)<8: continue
            if name=='vent' and any(lanes[x][y] for x in(c,c+1) for y in(r,r+1)): continue
            if claim(c,r,2,2,1) or (i%80>40 and claim(c,r,2,2,0)):
                for j in range(4): M[c+(j&1)][r+(j>>1)]=f"{name}{j}"
                block(c,r,2,2); done+=1; pos.append((c,r))
                if name in('seal','shut'):
                    for x in range(max(0,c-12),min(W,c+14)): lanes[x][r]=lanes[x][r+1]=True
        assert done==count,(n,name,done,count); return pos
    # two beacons in the middle lane, a third and two thirds of the way along
    beacons=[]
    for want in (82,148):
        for d in sorted(range(-26,27),key=abs):
            c=(want+d)//2*2
            if all(not(0<=x<W) or not str(M[x][y]).startswith("horn") for x in range(c-3,c+9) for y in range(8,14)) and claim(c,10,2,2):
                for j in range(4): M[c+(j&1)][10+(j>>1)]=f"beac{j}"
                block(c,10,2,2); beacons.append(c); break
        else:   # twin hulls have no middle lane: use the inner edge row below it
            for d in sorted(range(-26,27),key=abs):
                c=(want+d)//2*2; r=next((r for r in (12,14,8,6) if claim(c,r,2,2)),None)
                if r: 
                    for j in range(4): M[c+(j&1)][r+(j>>1)]=f"beac{j}"
                    block(c,r,2,2); beacons.append(c); break
    assert len(beacons)==2,(n,beacons)
    # hazard spots
    spots=[]
    if n==1:
        for a,b in p['ribs']: spots+=[(c,10) for c in range(a+5,b,12)][:2]
        spots=spots[:8]
    elif HAZN[n]:
        for i in range(HAZN[n]):
            lo=40+i*(W-90)//HAZN[n]
            for t in range(3000):
                c=(lo+rnd.randrange(0,(W-90)//HAZN[n]-4))//2*2
                r={0:rnd.randrange(5,9)*2,2:rnd.randrange(2,9)*2,4:10,5:10}[n]
                if n in(4,5):
                    if any(str(M[x][y]).startswith("horn") for x in range(c-6,min(W,c+8)) for y in range(H)): 
                        if t<2500: continue
                    spots.append((c,r)); break
                if claim(c,r,2,2,1):
                    if n==0:
                        for j in range(4): M[c+(j&1)][r+(j>>1)]=f"crat{j}"
                    block(c,r,2,2); spots.append((c,r)); break
    make.spots=spots
    scatter("seal",p['seals'],24,W-36); scatter("shut",p['shut'],40,W-40); scatter("vent",p['vents'],50,W-42); scatter("pod",p['pods'])
    # one eye on the head
    for r in(6,8,10): 
        if claim(24,r,2,2): 
            for j in range(4): M[24+(j&1)][r+(j>>1)]=f"eye{j}"
            break
    return bytes(tileid(M[c][r]) for c in range(W) for r in range(H)), M
def passable(M):
    """Breadth-first flight check: 24x16 craft, 4px forward / 2px vertical per frame."""
    solid=lambda x,y: str(M[x//8][y//8]).startswith("horn") if 0<=x<W*8 and 0<=y<H*8 else False
    for d in(1,-1):
        ys={y for y in range(0,161,2)}; x=40 if d>0 else W*8-64
        while 40<=x<=W*8-64:
            nx=x+4*d; pts=[(px,py) for px in(3,12,20) for py in(4,11)]
            ny={y+v for y in ys for v in(-2,0,2) if 0<=y+v<=160}
            ys={y for y in ny if not any(solid(nx+a,y+b) for a,b in pts)}
            if not ys: return False
            x=nx
    return True
