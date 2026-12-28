import numpy as np,pickle
from PIL import Image,ImageDraw,ImageFont
from mesh import *;from levels import *;import sprites as SPR,encode as EN
G={}
FT=dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ',["01110 10001 10001 11111 10001 10001 10001","11110 10001 10001 11110 10001 10001 11110","01111 10000 10000 10000 10000 10000 01111","11110 10001 10001 10001 10001 10001 11110","11111 10000 10000 11110 10000 10000 11111","11111 10000 10000 11110 10000 10000 10000","01111 10000 10000 10011 10001 10001 01111","10001 10001 10001 11111 10001 10001 10001","111 010 010 010 010 010 111","00111 00010 00010 00010 00010 10010 01100","10001 10010 10100 11000 10100 10010 10001","10000 10000 10000 10000 10000 10000 11111","10001 11011 10101 10101 10001 10001 10001","10001 11001 10101 10011 10001 10001 10001","01110 10001 10001 10001 10001 10001 01110","11110 10001 10001 11110 10000 10000 10000","01110 10001 10001 10001 10101 10010 01101","11110 10001 10001 11110 10100 10010 10001","01111 10000 10000 01110 00001 00001 11110","11111 00100 00100 00100 00100 00100 00100","10001 10001 10001 10001 10001 10001 01110","10001 10001 10001 10001 10001 01010 00100","10001 10001 10001 10101 10101 11011 10001","10001 01010 00100 00100 00100 01010 10001","10001 01010 00100 00100 00100 00100 00100","11111 00001 00010 00100 01000 10000 11111"]))
FT.update({'6':"01110 10000 11110 10001 10001 10001 01110",'7':"11111 00001 00010 00100 00100 01000 01000",'8':"01110 10001 10001 01110 10001 10001 01110",'9':"01110 10001 10001 01111 00001 00001 01110",'1':"010 110 010 010 010 010 111",'2':"01110 10001 00001 00110 01000 10000 11111",'3':"11110 00001 00001 01110 00001 00001 11110",'4':"10010 10010 10010 11111 00010 00010 00010",'5':"11111 10000 11110 00001 00001 10001 01110",'0':"01110 10011 10101 10101 10101 11001 01110",' ':"000 000 000 000 000 000 000",'.':"0 0 0 0 0 0 1",':':"0 0 1 0 1 0 0",'/':"001 001 010 010 010 100 100",'+':"000 000 010 111 010 000 000",'-':"000 000 000 111 000 000 000",'!':"1 1 1 1 1 0 1"})
def word3d(m,t,y,sz,c0,c1,depth=.8,curve=0.):
    W=sum(len(FT[c].split()[0])+1 for c in t)-1;x=-W*sz/2;W_=W*sz
    for c in t:
        rows=FT[c].split();mid=(x+len(rows[0])*sz/2)/(W_/2);yo=y-curve*mid*mid;zz=-curve*.8*mid*mid
        for r,row in enumerate(rows):
            for q,b in enumerate(row):
                if b=='1': k=r/6;col=c0*(1-k)+c1*k;m.box(x+q*sz,x+(q+1)*sz,yo-(r+1)*sz,yo-r*sz,zz-depth/2,zz+depth/2,col*.7,em=None,bottom=True);m.quad((x+q*sz,yo-(r+1)*sz,zz-depth/2-.01),(x+q*sz,yo-r*sz,zz-depth/2-.01),(x+(q+1)*sz,yo-r*sz,zz-depth/2-.01),(x+(q+1)*sz,yo-(r+1)*sz,zz-depth/2-.01),col,em=col*.35)
        x+=(len(rows[0])+1)*sz
def text(im,t,y,col,sc=1,x=None):
    W=(sum(len(FT[c].split()[0])+1 for c in t)-1)*sc;x=(256-W)//2 if x is None else x
    for sh in(1,0):
        q=x
        for c in t:
            rows=FT[c].split()
            for r,row in enumerate(rows):
                for k,b in enumerate(row):
                    if b=='1':
                        im[y+r*sc+sh:y+(r+1)*sc+sh,q+k*sc+sh:q+(k+1)*sc+sh]=(0,0,0) if sh else col
            q+=(len(rows[0])+1)*sc
def fullrender(i,k,ss=3):
    m,c=BUILD[i]();p,o=m.bake(c['sun'],c['sunc'],c['amb'],48,3.);cp=campath(LV[i])[k]
    sky=np.concatenate([np.repeat(c['sky'][:1],12,0),c['sky'],np.repeat(c['sky'][-1:],12,0)])
    return render(p,o,cp,F,128,HOR+12,256,192,ss,sky,c['fog'],c['f0'],c['f1'],40)[...,:3]
def over(im,m,cam,f,cx,cy,sun=(-.45,.85,-.6),sc=(.55,.55,.5),am=(.8,.78,.82)):
    p,o=m.bake(sun,sc,am,32,1.5);r=render(p,o,cam,f,cx,cy,256,192,3,np.zeros((192,256,3),np.float32));return im*(1-r[...,3:])+r[...,:3]
def screen(im,force,limit=446,STR=.16):
    S,pal=EN.choose_pal(im.astype(np.float32),STR,force);q=EN.quant(im,pal,STR);T={};nt=[]
    cells=[q[y:y+8,x:x+8] for y in range(0,192,8) for x in range(0,256,8)];U=[];key={};ids=[];cnt=[]
    for c in cells:
        k=None
        for f in range(4):
            g=c[:,::-1] if f&1 else c;g=g[::-1] if f&2 else g
            if g.tobytes() in key:k=(key[g.tobytes()],f);break
        if k is None: key[c.tobytes()]=len(U);U.append(c);cnt.append(0);k=(len(U)-1,0)
        cnt[k[0]]+=1;ids.append(k)
    A=pal[np.array(U)].astype(np.float32);n=len(U);lo=A.reshape(n,4,2,4,2,3).mean((2,4)).reshape(n,-1);FV=np.concatenate([A.reshape(n,-1)*.5,lo*2],1)
    D=((FV**2).sum(1)[:,None]+(FV**2).sum(1)[None]-2*FV@FV.T);np.fill_diagonal(D,1e18);alive=np.ones(n,bool);rep=np.arange(n);cnt=np.array(cnt,float)
    while alive.sum()>limit:
        C=np.where(alive[:,None]&alive[None],D*cnt[:,None],1e18);a,b=np.unravel_index(C.argmin(),C.shape);alive[a]=False;rep[rep==a]=b;cnt[b]+=cnt[a]
    ix=np.cumsum(alive)-1;print('uniq',n,'->',int(alive.sum()))
    return dict(S=S,pal=pal,tiles=np.array(U)[alive],nt=np.array([ix[rep[i]]|f<<9 for i,f in ids]))
def big(m,y,x,yaw,s=1.,t=None):
    m=SPR.turned(m,yaw)
    for i in range(len(m.p)): m.p[i]=m.p[i]*s+np.array([x,y,0],np.float32)
    return m
W_,Y_,A_=(1,1,1),(1,1,1/3*0),(1,2/3,0)
def build():
    out=[];cam=(0,0,-9.)
    im=fullrender(0,186)*.72
    mm=Mesh();word3d(mm,'EMBERSHELL',2.75,.14,rgb('fff070'),rgb('ff5000'),.5,.35);im=over(im,mm,cam,170,128,96)
    im=over(im,big(SPR.hero(.9,idle=1,lean=.05),-1.95,0,math.pi+.35,1.75),cam,170,128,96)
    text(im,'PRESS BUTTON 1',168,W_,1);text(im,'AN ORIGINAL 3D RENDERED ADVENTURE',180,(1/3,1,1),1);out.append(screen(im,(63,)))
    for i,k in((0,60),(1,30),(2,84)):
        im=fullrender(i,k);im[60:132]*=.18;im[60:62]=(1,2/3,0);im[130:132]=(1,2/3,0)
        text(im,f'WORLD {i+1}',70,(1,2/3,0),2);a,b=LV[i]['name'].split(' ',1);text(im,LV[i]['name'],98,W_,2 if len(LV[i]['name'])<18 else 1)
        text(im,'1 ROLL    2 JUMP',118,(2/3,2/3,1),1);out.append(screen(im,(63,)))
    im=fullrender(2,30)*.35;m2=Mesh();word3d(m2,'GAME OVER',1.6,.15,rgb('a0a0ff'),rgb('4030c0'),.5);im=over(im,m2,cam,170,128,96)
    im=over(im,big(SPR.ball(.4),-1.6,0,math.pi+.5,1.5),cam,170,128,96);text(im,'PRESS BUTTON 1',172,W_,1);out.append(screen(im,(63,)))
    im=fullrender(1,186)*.75;m2=Mesh();word3d(m2,'BEACONS LIT!',2.5,.125,rgb('fff070'),rgb('ff7000'),.5,.2);im=over(im,m2,cam,170,128,96)
    im=over(im,big(SPR.hero(.6,air=1,lean=0),-1.7,-.9,math.pi+.3,1.6),cam,170,128,96);im=over(im,big(SPR.beacon(1),-1.7,1.5,0,1.8),cam,170,128,96)
    text(im,'BRASA BROUGHT THE FIRE HOME',164,W_,1);text(im,'THANK YOU FOR PLAYING',177,(1,2/3,0),1);out.append(screen(im,(63,)))
    return out

def mapscreen():
    m=Mesh();rng=np.random.default_rng(3);nodes=[];cs=[rgb('9cc6e4'),rgb('a07050'),rgb('508858')]
    for i,(cx,cz) in enumerate([(-6.2,-1.2),(0,1.6),(6.2,-1.2)]):
        rk=[rgb('5c68a4'),rgb('5a4a58'),rgb('684c84')][i]
        m.lathe((cx,0,cz),[(1.2,-2.6),(2.4,-1.2),(3.0,-.25),(2.85,0),(0,0)],rk,11,cols=[rk*.7,rk,rk*1.1,cs[i]])
        P=[(-1.75,-.9),(.1,-1.7),(1.6,-.4)]
        for a,b in zip(P,P[1:]):
            for t in(.25,.42,.6,.78): q=(a[0]+(b[0]-a[0])*t+cx,.03,a[1]+(b[1]-a[1])*t+cz);m.lathe(q,[(.1,0),(.1,.05),(0,.05)],rgb('fff0c0'),6,em=np.ones(3)*.2)
        for a in P: m.lathe((a[0]+cx,0,a[1]+cz),[(.42,0),(.42,.1),(.3,.14),(0,.14)],rgb('ffa010'),10,em=(.25,.12,0));nodes.append((a[0]+cx,.1,a[1]+cz))
        if i<2: m.box(cx+3.0,cx+3.3,-.1,0,0,.1,rk) 
        if i==0:
            for x,z,h in((-1.2,.9,2.2),(-.1,1.5,3.),(.6,.5,1.6),(-2,.3,1.2)): m.spike((cx+x,0,cz+z),(cx+x,h,cz+z),.75,rgb('e8f2ff'),6,rng=rng,mid=.1)
            for k in range(3): m.spike((cx+2.2,0,cz-.6+k*.3),(cx+2.2+.3*k,1.1,cz-.6+k*.4),.14,rgb('30e0d0'),5,em=rgb('30e0d0')*.3)
        elif i==1:
            m.box(cx-1.7,cx+.4,0,1.3,cz+.2,cz+1.6,rgb('8a5030'),top=rgb('503040'),bev=.05);[m.lathe((cx-1.4+k*.7,0,cz+1.2),[(.22,0),(.17,2.6+k*.3),(.0,2.6+k*.3)],rgb('d06a38'),8) for k in range(3)]
            m.box(cx-1.4,cx-.9,.3,.9,cz+.17,cz+.2,rgb('ffb030'),em=rgb('ff9020')*.9);m.box(cx-.5,cx,.3,.9,cz+.17,cz+.2,rgb('ffb030'),em=rgb('ff9020')*.9);gear(m,(cx+1.0,1.,cz+1.2),.8,.1,2,rgb('d89038'),9)
        else:
            for x,z,h,r,c in((-1.2,1.0,2.2,1.0,'e84898'),(.4,1.5,3.0,1.1,'9058e0'),(2.2,-.5,1.0,.5,'38c8d8'),(-2.2,.2,.9,.45,'38c8d8')): shroom(m,(cx+x,0,cz+z),h,r,rgb(c),rng)
    m.light((0,1.5,1),(1.2,.6,.2),5);p,o=m.bake((-.45,.85,-.6),(.62,.6,.55),(.55,.55,.72),40,2.5)
    th=.62;R=SPR.rot(0,-th);D=26.;f=17.2*D;q=np.ascontiguousarray(p@R.T,np.float32)
    ys=np.arange(192)[:,None,None]/191;sky=np.broadcast_to(rgb('181040')*(1-ys)+rgb('304890')*ys,(192,256,3)).astype(np.float32).copy();r=np.random.default_rng(1)
    for _ in range(60): sky[r.integers(16,192),r.integers(0,256)]=rgb('a0a8ff')
    im=render(q,o,(0,0,-D),f*.78,128,84,256,192,3,sky)[...,:3];im[:24]=0;im[144:]=0;im[24:25]=(1,2/3,0);im[143:144]=(1,2/3,0)
    N=[]
    for n in nodes: v=R@np.array(n);N.append((int(128+f*.78*v[0]/(v[2]+D)),int(84-f*.78*v[1]/(v[2]+D))))
    return screen(im,(63,0),358),N
def results():
    im=fullrender(0,186)*.33;im=over(im,big(SPR.hero(.6,air=1,lean=0),-1.55,3.3,math.pi+.3,1.75),(0,0,-9.),170,128,96)
    im[40:160,8:168]=0;im[39:40,8:168]=(1,2/3,0);im[160:161,8:168]=(1,2/3,0);return screen(im,(63,0),358)
if __name__=='__main__':
    o=build();mp,N=mapscreen();o+=[mp,results()];pickle.dump(o,open('gen/scr.pkl','wb'));pickle.dump(N,open('gen/nodes.pkl','wb'));print(N);V=[]
    for s in o:
        q=np.zeros((192,256,3),np.uint8)
        for c in range(768):
            t=s['tiles'][s['nt'][c]&511];f=s['nt'][c]>>9;t=t[:,::-1] if f&1 else t;t=t[::-1] if f&2 else t;q[c//32*8:c//32*8+8,c%32*8:c%32*8+8]=s['pal'][t]
        V.append(q)
    Image.fromarray(np.concatenate([np.concatenate(V[:3],1),np.concatenate(V[3:6],1),np.concatenate(V[6:]+[V[0]*0],1)])).resize((1536,1152),0).save('shots/scr.png')
