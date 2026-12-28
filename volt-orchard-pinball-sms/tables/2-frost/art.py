# Frost Line: art. A night railway under the northern lights.
IB=hx(1,2,3); ICE=hx(2,3,3); DB=hx(0,0,2); MB_=hx(0,1,2); SN=hx(2,2,3)
rl=[raildist(r,X) for r in RAMP]
def background():
    st=[(0,(0,0,.8)),(60,(0,0,1.4)),(130,(0,.45,1.6)),(200,(0,.9,1.8)),(260,(.6,1.2,2.1)),(296,(1.3,1.5,2.4))]
    c=grad(st,Y)
    w=112+5*np.cos((X-88)*math.pi/16); A=np.exp(-((Y-w)/13)**2)[...,None]        # aurora curtain
    c=c*(1-.75*A)+hx(.2,2.3,1.3)*.75*A
    im=dith(c,Yi,Xs)
    for x,y,k in ((5,20,WH),(21,36,SN),(13,48,SN),(29,28,WH)): im[(Xs%32==x)&(Yi==y)]=k
    paint(im,ell(88,32,13,13),hx(0,1,2),.5); paint(im,ell(88,32,9.5,9.5),SN); paint(im,ell(88,31,8,8),WH)
    for a,b in ((85,29),(91,34),(86,36)): paint(im,ell(a,b,1.6,1.4),SN)
    # range of peaks on the horizon
    for px,py,sl_ in ((88,252,1.15),(56,266,.95),(120,266,.95),(24,258,1.0),(152,258,1.0)):
        h=py+np.abs(X-px)*sl_; m=(Y>=h)&(Y<304); im[m]=DB; im[m&(np.abs(X-px)<2.5+(Y-py)*.18)]=MB_
        cp=m&(Y<py+10+2.5*np.cos((X-px)*1.6)); im[cp]=SN; im[cp&(np.abs(X-px)<(Y-py)*.45)]=WH
        paint(im,np.where(Y<302,np.abs(Y-h)-.6,9),K,.6)
    gd=dith(grad([(298,(1.2,1.9,2.9)),(316,(.4,1.2,2.6)),(350,(0,.7,2)),(400,(0,.2,1.4)),(424,(0,0,.9))],Y),Yi,Xs)
    hl=300+2.5*np.cos((X-88)*math.pi/40); im=np.where((Y>=hl)[...,None],gd,im); paint(im,np.where(Y>hl-2,np.abs(Y-hl)-.7,9),WH)
    # track running up to the horizon
    ax=np.abs(X-88); hw=2+(Y-304)*.17; m=(Y>=304)&(Y<376)
    tz=np.sqrt(np.maximum(Y-303,0))*3.2
    im[m&(ax<hw*1.45)&((tz%2)<1)]=MR; im[m&(np.abs(ax-hw)<.55+(Y-304)*.008)]=SN
    # snowy pines
    def pine(cx,cy,s):
        paint(im,ell(cx,cy+13*s,8*s,2*s),K,.5); paint(im,seg(cx,cy+8*s,cx,cy+13*s,1.3*s),BR)
        for k,(yy_,w_) in enumerate(((8,8),(2,6.5),(-4,4.8))):
            q=np.maximum((np.abs(X-cx)-(Y-(cy+(yy_-9)*s))*w_/9)*.75,Y-(cy+yy_*s)); paint(im,q-1,K); paint(im,q,hx(0,1,1))
            paint(im,np.maximum(q,(Y-(cy+(yy_-4.2)*s))+np.abs(X-cx)*.3),SN); 
    for i in (-1,1): pine(88+i*28,334,1.05); pine(88+i*30,366,.8)
    return im
def fruit(im,x,y,kind,on):          # brass gear, ice crystal, signal lantern
    r=np.hypot(X-x,Y-y); th=np.arctan2(Y-y,X-x)
    paint(im,np.hypot(X-x,Y-y-2)-14.5,K,.6); paint(im,r-14.8,K)
    ring=[OR,CY,RD][kind]; paint(im,r-14,WH if on else ring); paint(im,np.maximum(r-14,-(np.hypot(X-x,Y-y-2)-14)),WH)
    paint(im,r-11.2,YE if on else K); paint(im,r-10.4,[hx(1,0,0),DB,hx(1,0,0)][kind] if not on else [RD,MB_,RD][kind])
    if kind==0:
        q=r-(7+1.6*np.clip(np.cos(th*8)*3,-1,1)); paint(im,q,BR if not on else OR); paint(im,q+1.2,OR if not on else YE); paint(im,ell(x,y-3,4.5,2.2),YE if not on else WH); paint(im,r-3,K); paint(im,r-1.6,CR)
    elif kind==1:
        for a in (0,60,120):
            c,s_=math.sin(math.radians(a))*9,math.cos(math.radians(a))*9; paint(im,seg(x-c,y-s_,x+c,y+s_,1),ICE if not on else WH)
            for z in (-1,1):
                for b in (-35,35):
                    c2,s2=math.sin(math.radians(a+b))*3.4,math.cos(math.radians(a+b))*3.4; paint(im,seg(x+z*c*.55,y+z*s_*.55,x+z*(c*.55+c2),y+z*(s_*.55+s2),.6),IB if not on else WH)
        paint(im,r-2.4,WH)
    else:
        paint(im,np.maximum(np.abs(X-x)-4.5,np.abs(Y-y-.5)-6),K); paint(im,ell(x,y,3.8,5),YE if on else OR); paint(im,ell(x,y+1,2,3),WH if on else YE)
        for z in (-6,7): paint(im,np.maximum(np.abs(X-x)-5.5,np.abs(Y-y-z)-1),GY)
rodsd=U(rails); wallsd=U([outer,lanewall]); wedsd=U(wedge); slsd=U(slingW); rfsd=roof[0]
def goal_art(im,i,on):              # one more carriage on the train
    x=56+16*i; paint(im,box(x-7.4,282.6,x+7.4,291.4)-.6,K); paint(im,box(x-7.4,282.6,x+7.4,291.4),RD if on else hx(0,1,1))
    paint(im,box(x-7.4,282.6,x+7.4,283.6),WH if on else MB_)
    for k in (-5,-1.6,1.8): paint(im,box(x+k,285,x+k+3,288),YE if on else K)
    for k in (-4.5,4.5): paint(im,np.hypot(X-x-k,Y-292)-2,K); paint(im,np.hypot(X-x-k,Y-292)-.9,GY if on else DK)
def table(on,spin):
    im=background()
    sh=np.roll(np.roll(np.minimum.reduce([rodsd,slsd,wedsd]),3,0),0,1); paint(im,sh,K,.55)
    # ---- mountain face and tunnel mouth
    face=box(27,190,100,229); st_=((Yi%6==5)|((Xi+(Yi//6%2)*6)%12==0))[...,None]
    im[face<0]=np.where(st_,K,hx(1,1,1))[face<0]
    arch_=np.minimum(box(33,214,96,230),ell(64.5,216,31,10)); paint(im,arch_-2.6,K); paint(im,arch_-1.8,GY); paint(im,arch_,K)
    paint(im,ell(64,215.5,15,6.5),hx(1,1,0)); paint(im,ell(64,215.5,10,5),OR if on else hx(1,0,0)); paint(im,ell(64,216,7.5,3.6),K)
    m=rfsd<0; im[m]=np.where(((Xi+Yi)%8<2)[...,None],MB_,hx(1,1,1))[m]
    d=np.where(rfsd<.6,-(np.roll(rfsd,5,0)),99); q=np.maximum(rfsd,d-1.2*np.cos(X*.8)); paint(im,q,WH); paint(im,np.maximum(rfsd,np.abs(d-1.2*np.cos(X*.8))-.8),SN); paint(im,np.abs(rfsd)-.6,K,.7)
    # ---- railway ramps: red rails on timber ties
    for k,(pd,pl) in enumerate(rl):
        mk=(Y<324); paint(im,np.where(mk&(((Y<228)&(X<140)&(k==0))|(Y<116)&(X<140)&(k==1)),pd-6.8,99),K,.75)
        paint(im,np.where(mk&(np.abs((pl%8)-4)<1.1),pd-6.4,99),BR)
        for c,o in ((K,1.7),(RD,.95)): paint(im,np.where(mk,np.abs(pd-6)-o,99),c)
        paint(im,np.where(mk,np.abs(pd-5.7)-.35,99),CR)
    for q in (rodsd,U(door)): paint(im,q-.4,K); paint(im,q+.2,GY); paint(im,q+1.1,WH)
    paint(im,wedsd-.5,K); paint(im,wedsd+.4,WH); paint(im,wedsd+1.6,IB); paint(im,wedsd+3.2,DB)
    paint(im,slsd-.6,K); paint(im,slsd+.4,YE if on else WH); paint(im,slsd+1.8,K); paint(im,slsd+2.6,CY if on else DB); paint(im,slsd+4.2,WH if on else hx(0,1,3))
    # ---- iron walls, pine forest outside the arch
    d=-wallsd; pl8=((Xi+(Yi//4%2)*4)%8==0)|(Yi%4==3); wc=np.where(pl8[...,None],K,DB); im[d>0]=wc[d>0]
    paint(im,np.where(d>-.6,-d,99),MB_); im[d>4.6]=wc[d>4.6]
    paint(im,np.abs(d-1.0)-.9,WH); paint(im,np.abs(d-2.4)-.6,CY); paint(im,np.abs(d-4.3)-.5,K)
    leaf=(outer[0]<-5)&(Y<96); im[leaf]=K
    for ox,oy in ((0,0),(8,8)):
        lx,ly=np.abs((Xi+ox)%16-7.5),(Yi+oy)%16
        m=leaf&(lx<1+(ly%8)*.8)&(ly<15); im[m]=hx(0,1,1); im[m&(ly%8<4)]=SN; im[m&(ly%8<2)]=WH
    for q in (gate,gate2): paint(im,q[0]-.7,K); paint(im,q[0]+.1,OR)
    ap=box(6.5,424,169,460); hole=np.abs(X-88)<27; im[ap<0]=K; m=(ap<0)&~hole; im[m]=np.where(((Xs+Yi)%8<4)[...,None],RD,WH)[m]
    m=(ap<0)&~hole&(Y>=430); im[m]=np.where((Yi%6==5)[...,None],K,DB)[m]
    # ---- lamps and toys
    for i,x in enumerate((64,88,112)): insert(im,x,60,'ICE'[i],on,CY)
    for i in range(4): insert(im,40+16*i,240,'RAIL'[i],on,YE)
    arrow(im,112,248,on,LI); arrow(im,88,128,on,LI); arrow(im,13,344,on,RD)
    insert(im,72,308,'A',on,CY); insert(im,104,308,'X',on,OR)
    for i in range(3): fruit(im,*BUMP[i],i,on)
    for i in range(4):
        q=drop[i][0]
        if on: paint(im,np.maximum(q,Y-226)+1,DK)
        else: paint(im,q-.4,K); paint(im,q+.5,CR); paint(im,np.maximum(q+1.2,226.5-Y),RD)
    for i in range(4):
        b=(X<170)&(X>=6); q=np.where(b,stand[i][0],99); paint(im,q-.4,K); paint(im,q+.4,WH); paint(im,q+1.3,LI if on else RD)
    m=(X>152)&(X<169)
    if spin: paint(im,np.where(m,np.abs(Y-236)-.9,99),WH)
    else: paint(im,np.where(m,np.abs(Y-236)-3.6,99),K); paint(im,np.where(m,np.abs(Y-236)-2.7,99),CY); paint(im,np.where(m,np.abs(Y-234.5)-.8,99),WH)
    ln=(X>=173)&(X<185.5)&(Y>=98)&(Y<417); im[ln]=K; im[ln&(np.abs(X-179.5)<1)&(Yi%8<4)]=DB
    im[(X>=173)&(X<186)&(Y>=424)]=K
    for i in range(5): goal_art(im,i,on)
    return np.round(im)
def flip_art(base,i,at=None,right=True):
    im=base.copy(); a=fang[i]; dx,dy=FL*math.cos(a),FL*math.sin(a); x,y=at or PIV
    if at and right: dx=-dx
    f=lambda k:seg(x,y,x+dx,y+dy,4.5+k,3+k)
    paint(im,f(.9),K); paint(im,f(0),RD); paint(im,f(-1),WH); paint(im,seg(x,y+1.2,x+dx,y+dy+1.2,2,1),SN,.8)
    paint(im,np.hypot(X-x,Y-y)-2,RD); return np.round(im)

def title():
    c=grad([(0,(0,0,.7)),(60,(0,.3,1.5)),(110,(.2,.9,2)),(140,(.9,1.4,2.4))],ty)
    for w,s_,k,col in ((84+9*np.sin(tx*math.pi/32),13,.8,hx(.2,2.6,1.3)),(100+6*np.sin(tx*math.pi/16+2),9,.6,hx(1.2,1.2,2.6))):
        A=np.exp(-((ty-w)/s_)**2)[...,None]*k; c=c*(1-A)+col*A
    im=dith(c,ty,tx)
    for px,py,sl_ in ((40,98,.8),(212,94,.85),(128,108,.75),(84,116,.9),(172,118,.9)):
        h=py+np.abs(tx-px)*sl_; m=ty>=h; im[m]=DB; im[m&((tx-px)<-(ty-py)*.15)]=MB_
        cp=m&(ty<py+12+3*np.cos((tx-px)*1.1)); im[cp]=SN; im[cp&(tx<px+1)]=WH
    m=ty>=146; g_=dith(grad([(146,(1.6,2.2,3)),(160,(.2,.8,2.2))],ty),ty,tx); im[m]=g_[m]
    # viaduct and night train
    bx=lambda x0,y0,x1,y1:np.maximum(np.maximum(x0-tx,tx-x1),np.maximum(y0-ty,ty-y1))
    br=bx(-9,136,265,150); ar=np.where(ty>139,np.hypot((tx+4)%32-16,(ty-151)*1.15)-11,9); paint(im,np.maximum(br,-ar),hx(1,1,1)); im[(ty>=136)&(ty<138)]=GY; paint(im,np.maximum(br,np.abs(ar)-.6),K)
    for i in range(5):
        x=20+i*31; paint(im,bx(x,121,x+28,133)-1,K); paint(im,bx(x,121,x+28,133),RD); paint(im,bx(x,121,x+28,122.4),WH); paint(im,bx(x,131,x+28,133),MR)
        for k in range(4): paint(im,bx(x+2.5+k*6.3,124,x+6.3+k*6.3,128.5),YE)
        for k in (6,22): paint(im,np.hypot(tx-x-k,ty-134)-2.2,K)
    x=176; paint(im,bx(x,117,x+13,133)-1,K); paint(im,bx(x,117,x+13,133),DR); paint(im,bx(x+3,120,x+9,125),YE)
    paint(im,bx(x+13,122,x+40,132)-1,K); paint(im,bx(x+13,122,x+40,132),hx(1,1,2)); paint(im,bx(x+13,123,x+40,124.5),SN)
    paint(im,bx(x+32,113,x+36,122)-1,K); paint(im,bx(x+32,113,x+36,122),GY); paint(im,np.hypot(tx-x-41,ty-125)-2.4,YE)
    for k in (4,15,24,33): paint(im,np.hypot(tx-x-k,ty-133)-3.4,K); paint(im,np.hypot(tx-x-k,ty-133)-1.6,RD)
    for a,b,r_ in ((206,107,4),(198,102,5),(187,99,6),(174,99,5)): paint(im,np.hypot(tx-a,(ty-b)*1.2)-r_,SN); paint(im,np.hypot(tx-a+1,(ty-b+1)*1.2)-r_+1.6,WH)
    im[ty>=152]=0
    logo(im,'FROST',38,8,6,[(0,WH),(.45,ICE),(1,hx(0,2,3))]); logo(im,'LINE',80,56,4,[(0,CR),(.4,YE),(1,hx(3,1,0))])
    return np.round(im)
OB=[('S0',20,34,2,2),('S1',20,36,2,2),('S2',0,34,2,2),('S3',0,36,2,2),('L0',7,6,2,3),('L1',10,6,2,3),('L2',13,6,2,3),('B0',4,11,4,4),('B1',14,11,4,4),('B2',5,17,4,4)]
OB+=[('T%d'%i,4+2*i,27,2,2) for i in range(4)]+[('V%d'%i,4+2*i,29,2,2) for i in range(4)]
OB+=[('RL',13,30,2,2),('RR',10,15,2,2),('KICK',0,42,3,2),('SPIN',19,28,3,3),('SL0',4,39,4,9),('SL1',14,39,4,9),('MS',12,37,2,3),('MH',8,37,2,3),('CELL',6,26,4,1)]
OB+=[('G%d'%i,6+2*i,35,2,2) for i in range(5)]      # goal pictures
def storm(p):                      # express: the night flushes violet
    r_,g_,b_=p&3,p>>2&3,p>>4&3
    if r_==g_==b_ or b_<=max(r_,0) or b_<g_: return p
    return min(3,max(r_,b_-(1 if g_ else 0)))|(g_//2)<<2|b_<<4

def visitor(k):                    # two 16x16 frames of the thing that flies about
    r,m=new(); ax=np.abs(xx-7.5); wy=4.5 if k else 10
    put_(r,m,np.hypot((ax-5)/1.5,(yy-wy)/1.1)<2.7,K); put_(r,m,np.hypot((ax-5)/1.5,(yy-wy)/1.1)<1.9,GY)
    put_(r,m,np.hypot(ax,(yy-7.5)/1.4)<4.4,K); put_(r,m,np.hypot(ax,(yy-7.5)/1.4)<3.5,WH); put_(r,m,(np.abs(ax-1.5)<.6)&(np.abs(yy-5)<1.1),YE); put_(r,m,(ax<1)&(yy==7),OR); put_(r,m,(ax<2)&((yy==10)|(yy==12)),GY); return r,m
