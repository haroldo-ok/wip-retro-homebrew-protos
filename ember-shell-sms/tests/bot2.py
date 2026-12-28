# Controller-only bot for every stage type. Reads RAM to sense, presses pad buttons to act.
from kit import *;import math
import stages as ST
from levels import LV,E,U,B,X,J,C,G,W
JET,HAM=8,9
STG=[(0,LV[0]),(2,ST.CHASE1),(4,0),(0,LV[1]),(3,ST.CART),(4,1),(0,LV[2]),(2,ST.CHASE3),(4,2)]
if ST.LITE: STG=[STG[i] for i in(0,1,2,5,8)]
def ph(e,i,ahead=0): return ((e.b('tick')+int(ahead)+(i<<4))&255)>>1&63
def sw(e,i,t,a,ahead=0): return math.sin(ph(e,i,ahead)*math.pi/32)*(a if t==HAM else a/2)
def jet_on(e,a,lo=0,hi=0): 
    t=(e.b('tick')+int(a))&127;return any(80<=((t+d)&127)<120 for d in range(lo,hi+1,3))
class Bot:
    def __init__(s,e,l): 
        s.e=e;s.l=l;s.m,s.L=STG[l];s.jump=0
        if s.m!=4: s.obj=sorted(s.L['obj'],key=lambda o:o[2])
    def btn(s,b): return b if s.e.n%8<4 else 0
    def corridor(s,D):          # D=+1 forward, -1 chase
        e=s.e;L=s.L;x,z,y=e.w('hx')/256,e.w('hz')/256,e.w('hy')/256;g=e.b('ground');k=0;cart=s.m==3
        P=L['plat'] if D>0 else L['plat'][::-1]
        near=lambda p:(p[0],p[1]) if D>0 else (p[1],p[0])
        cur=next((p for p in P if p[0]-.05<=z<=p[1]+.05),None);nx=[p for p in P if (near(p)[0]-z)*D>.01];n=nx[0] if nx else None
        F,Bk=(UP,DN) if D>0 else (DN,UP)
        edge=(near(cur)[1]-z)*D if cur else 9;gapw=(near(n)[0]-near(cur)[1])*D if cur and n else 0
        tx=cur[2] if cur else (n[2] if n else x)
        if n and gapw>.05 and edge<2.6: tx=max(max(cur[2]-cur[3]/2,n[2]-n[3]/2)+.5,min(min(cur[2]+cur[3]/2,n[2]+n[3]/2)-.5,x))
        if not cur and n: tx=n[2]
        k|=F;hold=False
        gap=gapw>.05 and edge<(.9 if not cart else 1.0)
        # hazards ahead
        bad=[];want=None
        for i,o in enumerate(s.obj):
            if e.b('ost',i)==1: continue
            d=(o[2]-z)*D;t=o[0]
            if not -.5<d<3.4: continue
            tk=max(0,d/.167)
            if t in(B,X,J,HAM):
                ox=o[1]+sw(e,i,t,o[3],tk)
                if t in(B,X) and not cart and d<1.6 and g and not gap and abs(ox-x)<1.1:
                    if not e.b('roll') and d>.15: k|=s.btn(B1)
                    if e.b('rcool') and d<1.3: hold=True
                elif t==B and cart: pass
                elif t==J and not cart and abs(ox-x)<.9 and 1.7<d<3.1 and g and edge>4.5: 
                    s.jump=max(s.jump,1);s.stomp=1
                    if d<2.9: s.jump=22
                elif not(t in(B,X) and not cart): bad.append((ox,.75,d))
            if t==JET and jet_on(e,o[3],0,int(tk)+9): bad.append((o[1],.62,d))
            if t in(U,G) and not cart and .1<d<1.4 and abs(o[1]-x)<.8 and g and not gap: k|=s.btn(B1)
            if t in(E,U,G) and .3<d<3.3 and want is None and edge>1.5: want=o[1]
        if cur:
            lo,hi=cur[2]-cur[3]/2+.55,cur[2]+cur[3]/2-.55
            if want is not None: tx=want
            tx=max(lo,min(hi,tx))
            if bad and not gap:
                c=[lo+(hi-lo)*q/16 for q in range(17)];ok=[q for q in c if all(abs(q-b[0])>b[1] for b in bad)]
                if ok: tx=min(ok,key=lambda q:abs(q-x)*1.0+abs(q-tx)*.3)
                nb=[b for b in bad if abs(b[0]-x)<b[1] and b[2]>.55 and b[2]<1.5]
                if nb and not cart and g and s.m!=2: hold=True
        if gap and g and s.jump<=1: s.jump=22
        if x<tx-.18:k|=RT
        elif x>tx+.18:k|=LT
        if hold and not gap: k&=~F;k|=Bk if e.w('vz')*D>20 else 0
        return k
    def boss(s):
        e=s.e;x,z,y=e.w('hx')/256,e.w('hz')/256,e.w('hy')/256;g=e.b('ground');bx,by,bz=[e.w(v)/256 for v in('bx','by','bz')];st,bt=e.b('bst'),e.b('bt');w=s.L;k=0;tx,tz=0,6.6
        if st==4:
            tx,tz=bx,bz-.5
            if abs(bx-x)<.8 and 0<bz-z<1.7 and g: k|=s.btn(B1)|UP
        elif st in(2,3):
            if w==1: tx=bx+(2.4 if (bx<0 if abs(bx)>.3 else 1) else -2.4) if st==3 else -bx*.2
            if w==1 and st==3: b=e.w('btx')/256;tx=b+2.4 if b<0 else b-2.4
            if w==2 and st==3: s.sd=getattr(s,'sd',1) if bt>2 else (-1 if x>0 else 1);tx=3.4*s.sd if bt>30 else -3.4*s.sd;tz=8
            if w==2 and st==3 and bt>44 and g and by<2.4 and s.jump<2: s.jump=22
        if w==0:
            for i in range(3):
                b=s.e.S['orb']+i*7-0xC000
                if e.ram[b]:
                    r=lambda q:(lambda v:v-65536 if v>32767 else v)(e.ram[b+q]|e.ram[b+q+1]<<8)/256
                    t=(r(3)-z)/.18
                    if 0<t<9 and abs(r(1)+r(5)*t-x)<.8 and g and not e.b('roll'): k|=s.btn(B1)
        if x<tx-.2:k|=RT
        elif x>tx+.2:k|=LT
        if z<tz-.25:k|=UP
        elif z>tz+.25:k|=DN
        return k
    def step(s):
        k={0:lambda:s.corridor(1),2:lambda:s.corridor(-1),3:lambda:s.corridor(1),4:s.boss}[s.m]()
        if s.jump>1:
            s.jump-=1;k=(k|(B2 if s.jump<20 else 0))&~B1
        else: s.jump=0
        return k
def play(e,l,maxf=60*150,log=print,hook=None):
    b=Bot(e,l);deaths=0;last=2;t0=e.n
    while e.n-t0<maxf:
        st=e.b('state')
        if st==8: return 'clear',deaths,(e.n-t0)//60
        if st in(5,7): return 'over',deaths,0
        if st==3 and last!=3: deaths+=1;log('   death s%d z=%.1f x=%.1f y=%.1f t=%d'%(l,e.w('hz')/256,e.w('hx')/256,e.w('hy')/256,(e.n-t0)//60))
        last=st;e.f(b.step() if st==2 else 0)
        if hook: hook(e)
    return 'time z=%.1f x=%.1f y=%.1f'%(e.w('hz')/256,e.w('hx')/256,e.w('hy')/256),deaths,0
if __name__=='__main__':
    for l in ([int(a) for a in sys.argv[1:]] or range(len(STG))):
        e=Emu();e.to_map();e.enter(l);print(l,play(e,l),'got',e.b('got'),'hits',e.b('hits'),flush=True)
