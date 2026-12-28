# Lantern Row: art. A narrow market street after dark, lit by paper lanterns.
RULE=[hx(1,0,0),RD,YE]             # panel divider
WN=hx(1,0,1); PL=hx(2,0,1); TE=hx(0,2,2); DT=hx(0,1,1); CO=hx(3,1,1)
rl=[raildist(r,X) for r in RAMP]
def lantern(im,x,y,s,on=True):
    paint(im,ell(x,y,8*s,8*s),hx(2,1,0),.35)
    paint(im,ell(x,y,5.2*s+1,4.4*s+1),K); paint(im,ell(x,y,5.2*s,4.4*s),RD if on else MR); paint(im,ell(x,y,2.6*s,4*s),OR if on else DR); paint(im,ell(x,y,1*s,3*s),YE if on else OR)
    for d in (-4.4,4.4): paint(im,np.maximum(np.abs(X-x)-2.2*s,np.abs(Y-y-d*s)-.7),BR)
def background():
    st=[(0,(.6,0,.9)),(70,(1,0,1.1)),(140,(1.4,0,1)),(200,(1.7,.1,.7)),(255,(2.1,.5,.2)),(294,(2.7,1.3,.1))]
    im=dith(grad(st,Y),Yi,Xs)
    for x,y,c in ((7,18,CR),(23,40,hx(2,1,2)),(14,86,hx(2,1,2)),(30,30,CR)): im[(Xs%32==x)&(Yi==y)]=c
    # strings of lanterns across the street
    for y0,xs in ((36,(60,88,116)),(122,(28,66,110,148))):
        w=y0-9+((X-88)/60)**2*-3; paint(im,np.where((X>12)&(X<164),np.abs(Y-w)-.6,9),K)
        for x in xs: lantern(im,x,y0,.95 if y0>100 else 1.05)
    # rooftops, then the lit shop fronts below them
    for px,py,w in ((88,252,30),(44,258,22),(132,258,22),(12,254,20),(164,254,20)):
        a=np.abs(X-px); h=py+np.maximum(0,(a*.42-(a/w)**3*5)); m=(Y>=h)&(a<w)&(Y<302); im[m]=WN
        e=np.where((a<w+2)&(Y<290),np.abs(Y-h)-1.3,9); paint(im,e-.8,K); paint(im,e,CO)
        m=(Y>py+17)&(a<w-6)&(Y<300); im[m]=MR; im[m&(np.abs((a%9)-4.5)<2.9)&(Y>py+21)&(Y<297)]=OR; im[m&(np.abs((a%9)-4.5)<1.6)&(Y>py+23)&(Y<294)]=YE
    # cobbled street with a warm pool of light
    lg=np.exp(-((X-88)/46)**2-((Y-330)/44)**2)[...,None]
    c=grad([(300,(1.5,.7,.5)),(340,(1,.4,.6)),(400,(.5,0,.7)),(424,(.3,0,.4))],Y)+lg*hx(.9,.6,0)
    gd=dith(np.round(c*2)/2,Yi,Xs); m=Y>=301; im[m]=gd[m]
    row=Yi//4; co=(Yi%4==3)|((Xs+(row%2)*4)%8==0); im[m&co&(Y<418)]=WN; im[(Yi>=300)&(Yi<302)]=K
    for i in (-1,1): lantern(im,88+i*24,336,1.35); paint(im,seg(88+i*24,322,88+i*24,328,.7),K)
    # a parasol stand in the middle of the street
    q=np.maximum(ell(88,360,17,12),Y-360); paint(im,ell(88,373,12,2.6),K,.6); paint(im,seg(88,358,88,372,1.2),BR); paint(im,q-1.1,K); paint(im,q,TE)
    ax=np.abs(X-88)/np.sqrt(np.maximum(.05,1-((Y-360)/12)**2)); im[(q<-.5)&(((ax/17*4).astype(int))%2==0)]=CR; paint(im,ell(88,348.4,1.6,1.6),YE)
    return im
def fruit(im,x,y,kind,on):          # paper lantern, noodle bowl, parasol
    r=np.hypot(X-x,Y-y); th=np.arctan2(Y-y,X-x)
    paint(im,np.hypot(X-x,Y-y-2)-14.5,K,.6); paint(im,r-14.8,K)
    ring=[RD,TE,YE][kind]; paint(im,r-14,WH if on else ring); paint(im,np.maximum(r-14,-(np.hypot(X-x,Y-y-2)-14)),CR); paint(im,r-11.2,YE if on else K)
    if kind==0:
        paint(im,r-10.4,MR if not on else RD); paint(im,ell(x,y,8.6,7),RD if not on else OR); paint(im,ell(x,y,5,6.6),OR if not on else YE); paint(im,ell(x,y,1.8,5.6),YE if not on else WH)
        for d in (-7,7): paint(im,np.maximum(np.abs(X-x)-3.2,np.abs(Y-y-d)-1.1),BR)
    elif kind==1:
        paint(im,r-10.4,DT if not on else TE); paint(im,r-8,CR if not on else WH); paint(im,r-6.6,OR if not on else YE)
        for d in (-3.4,-.4,2.6): w=np.where(r<6,np.abs(Y-y-d-1.1*np.sin((X-x)*1.1))-.6,9); paint(im,w,YE if not on else WH)
        paint(im,ell(x+2.6,y-2.4,2,2),RD); paint(im,ell(x-3,y+2.8,1.7,1.7),GR)
    else:
        sec=np.cos(th*6)>0; m=r<10.4; im[m]=(CO if not on else WH); im[m&sec]=(CR if not on else YE)
        paint(im,np.abs(r-6.6)-.5,PL); paint(im,r-2,K); paint(im,r-1.1,YE)
def goal_art(im,i,on):              # one more small lantern lit on the string
    x=56+16*i; paint(im,np.where(np.abs(X-88)<40,np.abs(Y-282)-.6,9),K); paint(im,ell(x,288.4,5.6,5.4),K); paint(im,ell(x,288.4,4.6,4.4),OR if on else MR); paint(im,ell(x,288.4,2.2,3.8),YE if on else DR)
    if on: paint(im,ell(x,288,1,2.4),WH)
    for d in (283.6,293.2): paint(im,np.maximum(np.abs(X-x)-2,np.abs(Y-d)-.7),BR)
rodsd=U(rails); wallsd=U([outer,lanewall]); wedsd=U(wedge); slsd=U(slingW); rfsd=roof[0]
def table(on,spin):
    im=background()
    sh=np.roll(np.roll(np.minimum.reduce([rodsd,slsd,wedsd]),3,0),0,1); paint(im,sh,K,.55)
    # ---- closed shop on the left: shutters behind the first two targets
    q=box(28,196,76,222); paint(im,q-1,K); im[q<0]=np.where((Yi%4==3)[...,None],K,MR)[q<0]; im[(q<0)&(Yi%4==0)]=DR
    # ---- the stall on the right: counter, warm light, steam
    q=box(102,200,148,231); paint(im,q,K)
    paint(im,ell(124,216,17,8),hx(1,0,0)); paint(im,ell(124,216.5,11,6),OR if on else hx(1,1,0)); paint(im,ell(124,217,8,4),K)
    for k in range(6): x=106+k*8; paint(im,np.maximum(box(x-3.6,200,x+4.4,207),ell(x+.4,203,4.6,5)),CR if k%2 else RD)
    # ---- long tiled roof with an upturned edge
    m=rfsd<0; ln=184+(X-28)*14/120; k=(Y-ln)
    im[m]=np.where((((Xi+((k//5).astype(int)%2)*4)%8==0)|(k%5<1))[...,None],K,TE)[m]; im[m&(k%5>=1)&(k%5<2.2)]=hx(1,3,3)
    paint(im,np.maximum(rfsd,-(np.roll(rfsd,3,0))),YE); paint(im,np.abs(rfsd)-.6,K,.7)
    # ---- ribbon ramps
    for kk,(pd,pl) in enumerate(rl):
        mk=(Y<324); dark=((Y<240)&(X>70)&(X<150)&(kk==0))|((Y<116)&(X>30)&(kk==1))
        paint(im,np.where(mk&dark,pd-6.8,99),K,.75)
        paint(im,np.where(mk&(np.abs((pl%8)-4)<1.1),pd-6.4,99),PL)
        for c,o in ((K,1.7),(YE,.95)): paint(im,np.where(mk,np.abs(pd-6)-o,99),c)
        paint(im,np.where(mk,np.abs(pd-5.7)-.35,99),WH)
    for q in (rodsd,U(door)): paint(im,q-.4,K); paint(im,q+.2,GY); paint(im,q+1.1,WH)
    paint(im,wedsd-.5,K); paint(im,wedsd+.4,YE); paint(im,wedsd+1.6,RD); paint(im,wedsd+3.2,MR)
    paint(im,slsd-.6,K); paint(im,slsd+.4,YE if on else WH); paint(im,slsd+1.8,K); paint(im,slsd+2.6,OR if on else DT); paint(im,slsd+4.2,YE if on else TE)
    # ---- lacquered walls, fans of tiles outside the arch
    d=-wallsd; pl8=((Xi+(Yi//4%2)*4)%8==0)|(Yi%4==3); wc=np.where(pl8[...,None],K,MR); im[d>0]=wc[d>0]
    paint(im,np.where(d>-.6,-d,99),DR); im[d>4.6]=wc[d>4.6]
    paint(im,np.abs(d-1.0)-.9,YE); paint(im,np.abs(d-2.4)-.6,RD); paint(im,np.abs(d-4.3)-.5,K)
    leaf=(outer[0]<-5)&(Y<96); im[leaf]=K
    for oy in (8,0):
        lx=(Xi+(8 if oy else 0))%16-7.5; ly=(Yi+oy)%16-15.5; r_=np.hypot(lx,ly); m=leaf&(r_<8)&((Yi+oy)%16>=8)
        im[m]=DT; im[m&(r_<6.6)]=TE; im[m&(r_<4.6)]=K; im[m&(r_<3.4)]=OR
    for q in (gate,gate2): paint(im,q[0]-.7,K); paint(im,q[0]+.1,CY)
    ap=box(6.5,424,169,460); hole=np.abs(X-88)<27; im[ap<0]=K; m=(ap<0)&~hole; im[m]=np.where(((Xs//4)%2==0)[...,None],RD,YE)[m]
    m=(ap<0)&~hole&(Y>=430); im[m]=np.where((Yi%6==5)[...,None],K,MR)[m]
    # ---- lamps and toys
    for i,x in enumerate((64,88,112)): insert(im,x,60,'TEA'[i],on,OR)
    for i in range(4): insert(im,target[i][0]+8,240,'GLOW'[i],on,YE)
    arrow(im,88,248,on,LI); arrow(im,96,128,on,LI); arrow(im,13,344,on,RD)
    insert(im,72,308,'R',on,CO); insert(im,104,308,'2',on,CY)
    for i in range(3): fruit(im,*BUMP[i],i,on)
    for i in range(4):
        q=drop[i][0]
        if on: paint(im,np.maximum(q,Y-226)+1,DK)
        else: paint(im,q-.4,K); paint(im,q+.5,WH); paint(im,np.maximum(q+1.2,226.5-Y),OR)
    for i in range(4):
        b=(X<170)&(X>=6); q=np.where(b,stand[i][0],99); paint(im,q-.4,K); paint(im,q+.4,WH); paint(im,q+1.3,LI if on else CY)
    m=(X>152)&(X<169)
    if spin: paint(im,np.where(m,np.abs(Y-236)-.9,99),WH)
    else: paint(im,np.where(m,np.abs(Y-236)-3.6,99),K); paint(im,np.where(m,np.abs(Y-236)-2.7,99),RD); paint(im,np.where(m,np.abs(Y-234.5)-.8,99),YE)
    ln=(X>=173)&(X<185.5)&(Y>=98)&(Y<417); im[ln]=K; im[ln&(np.abs(X-179.5)<1)&(Yi%8<4)]=PL
    im[(X>=173)&(X<186)&(Y>=424)]=K
    for i in range(5): goal_art(im,i,on)
    return np.round(im)
def flip_art(base,i,at=None,right=True):
    im=base.copy(); a=fang[i]; dx,dy=FL*math.cos(a),FL*math.sin(a); x,y=at or PIV
    if at and right: dx=-dx
    f=lambda k:seg(x,y,x+dx,y+dy,4.5+k,3+k)
    paint(im,f(.9),K); paint(im,f(0),TE); paint(im,f(-1),hx(1,3,3)); paint(im,seg(x,y-1.2,x+dx,y+dy-1.2,2,1),WH,.8)
    paint(im,np.hypot(X-x,Y-y)-2,YE); return np.round(im)

def title():
    im=dith(grad([(0,(.4,0,.8)),(60,(1.1,0,1.2)),(110,(2,.3,.6)),(140,(3,1.4,.1))],ty),ty,tx)
    # street receding between two rows of shops
    for side in (0,1):
        x_=tx if side==0 else 255-tx
        top_=86+x_*.42; m=(ty>=top_)&(x_<106)&(ty<152); im[m]=MR
        for k,(a,b) in enumerate(((0,34),(36,64),(66,88),(90,104))):
            r0=80+a*.42; e=np.where((x_>=a)&(x_<=b),np.abs(ty-(80+x_*.42)-((x_-(a+b)/2)/(b-a))**2*-6)-2.4+k*.35,9); paint(im,e-1,K); paint(im,e,TE if k%2==0 else RD); paint(im,np.where((x_>=a)&(x_<=b),e+1.6,9),hx(1,3,3) if k%2==0 else OR)
            w=(b-a); m=(x_>a+w*.18)&(x_<b-w*.18)&(ty>98+(a+b)/2*.36)&(ty<146-(a+b)/2*.05); im[m]=OR; m2=m&(np.abs((x_-a)%max(4,w/4)-max(4,w/4)/2)>.8); im[m2]=YE; im[m&(ty>136-(a+b)*.02)]=BR
    m=ty>=146; c=dith(grad([(146,(1.7,.8,.3)),(153,(.7,.2,.6))],ty),ty,tx); im[m]=c[m]
    def lan(x,y,s_):
        paint(im,E(x,y,13*s_,12*s_),hx(3,1,0),.3); paint(im,SG(x,y-22*s_,x,y-9*s_,.6),K)
        paint(im,E(x,y,9*s_+1.2,8*s_+1.2),K); paint(im,E(x,y,9*s_,8*s_),RD); paint(im,E(x,y,5.4*s_,7.6*s_),OR); paint(im,E(x,y,2.2*s_,6*s_),YE); paint(im,E(x-3*s_,y-3*s_,1.4*s_,1.8*s_),WH)
        for d in (-8,8): paint(im,np.maximum(np.abs(tx-x)-3.6*s_,np.abs(ty-y-d*s_)-1.2),BR)
        for k in (-1.5,0,1.5): paint(im,SG(x+k*s_,y+9*s_,x+k*s_,y+14*s_,.5),YE)
    for x,y,s_ in ((24,88,1.15),(231,88,1.15),(66,104,.85),(189,104,.85),(96,112,.6),(159,112,.6),(127.5,100,1.5)): lan(x,y,s_)
    im[ty>=152]=0
    logo(im,'LANTERN',24,10,5,[(0,CR),(.4,YE),(1,hx(3,1,0))]); logo(im,'ROW',92,52,4,[(0,WH),(.4,hx(1,3,3)),(1,TE)])
    return np.round(im)
OB=[('S0',20,34,2,2),('S1',20,36,2,2),('S2',0,34,2,2),('S3',0,36,2,2),('L0',7,6,2,3),('L1',10,6,2,3),('L2',13,6,2,3),('B0',4,11,4,4),('B1',15,11,4,4),('B2',13,17,4,4)]
OB+=[('T%d'%i,target[i][0]//8,27,2,2) for i in range(4)]+[('V%d'%i,target[i][0]//8,29,2,2) for i in range(4)]
OB+=[('RL',10,30,2,2),('RR',11,15,2,2),('KICK',0,42,3,2),('SPIN',19,28,3,3),('SL0',4,39,4,9),('SL1',14,39,4,9),('MS',8,37,2,3),('MH',12,37,2,3),('CELL',13,26,5,1)]
OB+=[('G%d'%i,6+2*i,35,2,2) for i in range(5)]      # goal pictures
def storm(p):                      # rush hour: the wine-dark sky turns to teal
    r_,g_,b_=p&3,p>>2&3,p>>4&3
    if r_==g_==b_ or g_>=r_ or (r_==3 and g_>=1) or b_==0: return p
    return 0|min(3,r_)<<2|min(3,max(1,b_)+1)<<4
def visitor(k):                    # a moth, wings open and closed
    r,m=new(); ax=np.abs(xx-7.5); w=5 if k else 2.6
    for c,o in ((K,1),(CR if k else GY,0)):
        put_(r,m,np.hypot((ax-w*.75)/(w*.8+o),(yy-6)/(4.4+o))<1,c); put_(r,m,np.hypot((ax-w*.55)/(w*.55+o),(yy-11)/(2.8+o))<1,c)
    if k: put_(r,m,np.hypot(ax-4.2,yy-6)<1.5,OR)
    put_(r,m,(ax<1)&(yy>3)&(yy<13),K); put_(r,m,(np.abs(ax-2)<.6)&(yy>=1)&(yy<4),K); return r,m
