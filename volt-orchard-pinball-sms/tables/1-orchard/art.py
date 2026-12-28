# Volt Orchard: art
raw=RAMP[0]
TIES_FROM_FOOT=False; RULE=[hx(1,0,0),OR,YE]
pd,pl=raildist(raw,XM)
def background():
    st=[(0,(0,0,.9)),(70,(0,0,1.3)),(130,(.55,0,1.7)),(200,(1.2,0,1.6)),(250,(1.9,.2,1.3)),(292,(2.6,.9,.6)),(300,(2.8,1.3,.4))]
    im=dith(grad(st,Y),Yi,Xs)
    # ground: dusk-lit meadow
    gd=dith(grad([(300,(.6,1.6,0)),(316,(0,1.5,.3)),(350,(0,1,.35)),(400,(0,.6,.5)),(424,(0,.2,.6))],Y),Yi,Xs)
    hill=300+3*np.cos((X-88)*math.pi/40); im=np.where((Y>=hill)[...,None],gd,im)
    paint(im,np.where(Y>=hill-1.2,np.abs(Y-hill)-.7,9),LI,.9)
    # stars repeat on a 32 px grid
    for x,y,c in ((5,20,WH),(21,44,hx(2,2,3)),(13,76,hx(2,2,3)),(29,92,WH)): im[(Xs%32==x)&(Yi==y)]=c
    # crescent moon and cloud bands behind the lanes
    m=np.maximum(ell(88,30,10,10),-ell(93,27.5,8.5,8.5)); paint(im,ell(88,30,14,14),hx(0,1,2),.5); paint(im,m,CR)
    def cloud(x,y,s,c,h):
        q=np.minimum.reduce([ell(x,y,13*s,4.5*s),ell(x-6*s,y-3*s,6*s,4.5*s),ell(x+3*s,y-5*s,7.5*s,5.5*s)]); q=np.maximum(q,Y-y-3*s)
        paint(im,q,c); paint(im,np.maximum(q,-(np.roll(q,2,0))),h)
    for sx in (1,-1):
        cloud(88+sx*44,83,1,hx(1,0,2),hx(2,1,3)); cloud(88+sx*66,152,.9,hx(1,0,2),hx(2,1,3))
    # orchard rows on the meadow
    def tree(cx,cy,s):
        q=np.minimum.reduce([ell(cx,cy-4*s,7*s,6*s),ell(cx-4.5*s,cy,5*s,4.5*s),ell(cx+4.5*s,cy,5*s,4.5*s)])
        paint(im,ell(cx,cy+8*s,8*s,2*s),K,.6); paint(im,seg(cx,cy,cx,cy+8*s,1.2*s),BR); paint(im,q-1,K); paint(im,q,DG)
        paint(im,np.minimum.reduce([ell(cx,cy-5.5*s,5*s,3.6*s),ell(cx-4.5*s,cy-1.2*s,3.4*s,2.6*s),ell(cx+4.5*s,cy-1.2*s,3.4*s,2.6*s)]),GR)
        for a,b in ((0,-4),(-4,0),(4,0)): paint(im,ell(cx+a*s,cy+b*s,1.3,1.3),RD)
    for i in (-1,1): tree(88+i*24,340,1.25)
    tree(88,356,1.5)
    return im

def fruit(im,x,y,kind,on):
    r=ell(x,y,1,1); r=np.hypot(X-x,Y-y)
    paint(im,np.hypot(X-x,Y-y-2)-14.5,K,.6)
    paint(im,r-14.8,K); ring=[OR,LI,PK][kind]
    paint(im,r-14,WH if on else ring); paint(im,np.maximum(r-14,-(np.hypot(X-x,Y-y-2)-14)),WH)
    paint(im,r-11.2,YE if on else K)
    lo,mi,hi=[(DR,hx(3,1,0),hx(3,2,1)),(DG,GR,LI),(hx(1,0,1),hx(2,0,2),PK)][kind]
    if on: lo,mi,hi=mi,hi,WH
    paint(im,r-10.2,lo); paint(im,ell(x,y-2,8.6,7.6),mi); paint(im,ell(x,y-4.5,5,3.2),hi)
    if kind==1:
        paint(im,r-10.2,CR if on else LI); paint(im,r-8.6,WH if on else GR)
        for a in range(0,180,45):
            c,s_=math.cos(math.radians(a))*9,math.sin(math.radians(a))*9
            paint(im,seg(x-c,y-s_,x+c,y+s_,.7),LI)
    else:
        paint(im,np.maximum(np.abs(X-x)-.4,np.maximum(y-6-Y,Y-y-7)),lo,.8)
        for s_ in (-1,1): paint(im,ell(x+s_*3.2,y-9,3.6,1.8),GR if not on else LI)
rodsd=U(rails); wallsd=U([outer,lanewall]); wedsd=U(wedge); slsd=U(slingW); rfsd=roof[0]
def goal_art(im,i,on):              # an apple that ripens
    x=56+16*i; r=np.minimum(ell(x-2,289,4.6,5),ell(x+2,289,4.6,5)); paint(im,r-1.2,K); paint(im,r,RD if on else DG)
    paint(im,ell(x-2.2,286.8,1.6,1.4),WH if on else GR); paint(im,seg(x,285,x+1.5,281.8,.8),BR); paint(im,ell(x+3.6,282.4,2.4,1.3),LI if on else DG)
def table(on,spin):
    im=background()
    # soft shadows
    sh=np.roll(np.roll(np.minimum.reduce([rodsd,slsd,wedsd]),3,0),0,1); paint(im,sh,K,.55)
    # ---- barn front behind the target bank
    bx=box(50,184,125,229); paint(im,bx,K)
    pk=np.where(Yi%6==5,1.0,0)[...,None]
    fac=np.where(pk>0,MR,hx(2,0,0)); q=box(54,186,121,202); im[q<0]=fac[q<0]
    dr=np.maximum(box(60,198,115,227),-(np.minimum(Y-198,99))); im[box(54,202,121,228)<0]=K
    for x in (56,119): pass
    paint(im,box(56,200.5,119,202.5),CR)
    glow=ell(88,212,15,9); paint(im,glow,hx(1,1,0)); paint(im,ell(88,212,9.5,6.5),OR if on else hx(1,0,0)); paint(im,ell(88,212.5,7.5,5),K)
    # lamp sign over the doorway
    # ---- roof: shingles with a lit ridge
    shg=np.where(((Yi+0)%5==4)|((Xs+(Yi//5%2)*4)%8==0),0,1)[...,None]
    rc=np.where(shg>0,np.where((Yi%5<2)[...,None],hx(3,1,0),hx(2,1,0)),MR); m=rfsd<0; im[m]=rc[m]
    paint(im,np.maximum(rfsd,-(np.roll(rfsd,3,0))),YE); paint(im,np.abs(rfsd)-.6,K,.7)
    # ---- wire ramps
    mk=(Y<324)
    paint(im,np.where(mk&(Y<228),pd-6.8,99),K,.75)
    tie=np.where(mk&(np.abs((pl%8)-4)<.8),pd-6,99); paint(im,tie,hx(1,1,2))
    for c,o in ((K,1.7),(CY,.95)): paint(im,np.where(mk,np.abs(pd-6)-o,99),c)
    paint(im,np.where(mk,np.abs(pd-5.7)-.35,99),WH)
    # ---- rods, wedges, slings
    for q in (rodsd,U(door)): paint(im,q-.4,K); paint(im,q+.2,DK*1.0+1); paint(im,q+1.1,WH)
    paint(im,wedsd-.5,K); paint(im,wedsd+.4,OR); paint(im,wedsd+1.6,BR); paint(im,wedsd+3.2,MR)
    paint(im,slsd-.6,K); paint(im,slsd+.4,YE if on else WH); paint(im,slsd+1.8,K); paint(im,slsd+2.6,OR if on else DR)
    paint(im,slsd+4.2,YE if on else RD)
    # ---- outer walls: bevelled wood, leaves outside the arch
    d=-wallsd; pl8=((Xi+(Yi//4%2)*4)%8==0)|(Yi%4==3)
    w=d>-.5; wc=np.where(pl8[...,None],K,MR); im[d>0]=wc[d>0]
    paint(im,np.where(d>-.6,-d-.0,99),BR); im[d>4.6]=wc[d>4.6]
    paint(im,np.abs(d-1.0)-.9,YE); paint(im,np.abs(d-2.4)-.6,OR); paint(im,np.abs(d-4.3)-.5,K)
    leaf=(outer[0]<-5)&(Y<96); im[leaf]=K
    for ox,oy,c,h in ((0,0,DG,GR),(8,8,DG,GR)):
        lx,ly=(Xi+ox)%16-7.5,(Yi+oy)%16-7.5
        q=np.hypot(lx,ly)-6.3; im[leaf&(q<0)]=c; im[leaf&(np.hypot(np.abs(lx)-2.5,ly+2)<2.6)]=h; im[leaf&(np.hypot(np.abs(lx)-2.5,ly+3)<1.2)]=LI
    # gates
    for q in (gate,gate2): paint(im,q[0]-.7,K); paint(im,q[0]+.1,CY)
    # ---- apron
    ap=box(6.5,424,169,460); hole=np.abs(X-88)<27
    im[(ap<0)]=K; m=(ap<0)&~hole; pt=((Xs+Yi)%8<4)[...,None]; im[m]=np.where(pt,YE,K)[m]
    m=(ap<0)&~hole&(Y>=430); im[m]=np.where((Yi%6==5)[...,None],K,MR)[m]
    # ---- lamps and playfield toys
    for i,x in enumerate((64,88,112)): insert(im,x,60,'SAP'[i],on,LI)
    for i in range(4): insert(im,64+16*i,240,'VOLT'[i],on,CY)
    arrow(im,40,248,on,LI); arrow(im,136,248,on,LI)
    arrow(im,13,344,on,RD)
    insert(im,72,308,'S',on,PK); insert(im,104,308,'H',on,CY)
    for i in range(3): fruit(im,*BUMP[i],i,on)
    for i in range(4):
        q=drop[i][0]
        if on: paint(im,np.maximum(q,Y-226)+1,DK)
        else: paint(im,q-.4,K); paint(im,q+.5,CR); paint(im,np.maximum(q+1.2,226.5-Y),CY)
    for i in range(4):
        b=(X<170)&(X>=6); q=np.where(b,stand[i][0],99); paint(im,q-.4,K); paint(im,q+.4,WH); paint(im,q+1.3,LI if on else RD)
    m=(X>154)&(X<168)
    if spin: paint(im,np.where(m,np.abs(Y-236)-.9,99),WH)
    else: paint(im,np.where(m,np.abs(Y-236)-3.6,99),K); paint(im,np.where(m,np.abs(Y-236)-2.7,99),OR); paint(im,np.where(m,np.abs(Y-234.5)-.8,99),YE)
    # launch lane
    ln=(X>=173)&(X<185.5)&(Y>=98)&(Y<417); im[ln]=K; im[ln&(np.abs(X-179.5)<1)&(Yi%8<4)]=hx(1,1,2)
    im[(X>=173)&(X<186)&(Y>=424)]=K
    for i in range(5): goal_art(im,i,on)
    return np.round(im)
def flip_art(base,i,at=None,right=True):
    im=base.copy(); a=fang[i]; dx,dy=FL*math.cos(a),FL*math.sin(a); x,y=at or PIV
    if at and right: dx=-dx
    f=lambda k:seg(x,y,x+dx,y+dy,4.5+k,3+k)
    paint(im,f(.9),K); paint(im,f(0),OR); paint(im,f(-1),YE); paint(im,seg(x,y-1.2,x+dx,y+dy-1.2,2,1),WH,.8)
    paint(im,np.hypot(X-x,Y-y)-2,RD); return np.round(im)

def title():
    st=[(0,(0,0,.6)),(40,(.4,0,1.5)),(90,(1.4,0,1.7)),(122,(2.6,.7,.9)),(134,(3,1.7,.4))]
    im=dith(grad(st,ty),ty,tx)
    def cloud(x,y,s_,c,h):
        q=np.minimum.reduce([E(x,y,24*s_,7*s_),E(x-10*s_,y-5*s_,11*s_,8*s_),E(x+7*s_,y-8*s_,13*s_,10*s_)]); q=np.maximum(q,ty-y-4*s_)
        paint(im,q,c); paint(im,np.maximum(q,-np.roll(q,3,0)),h)
    cloud(34,96,1.1,hx(1,0,2),hx(2,1,3)); cloud(222,96,1.1,hx(1,0,2),hx(2,1,3))
    hl=132+4*np.cos((tx-128)*math.pi/32); m=ty>=hl; g=dith(grad([(128,(.4,1.8,0)),(150,(0,1,.2)),(160,(0,.2,.2))],ty),ty,tx); im[m]=g[m]
    paint(im,np.where(m,ty-hl-1.4,9),LI)
    for p in ([(128,86),(120,98),(133,104),(123,120),(131,124),(127,142)],[(120,98),(106,107)],[(133,104),(148,113)]):
        for w,c in ((2.6,hx(1,1,3)),(1.1,WH)):
            for a,b in zip(p,p[1:]): paint(im,SG(*a,*b,w),c,.8 if w>2 else 1)
    def tree(cx,cy,s_):
        q=np.minimum.reduce([E(cx,cy-9*s_,15*s_,13*s_),E(cx-11*s_,cy,11*s_,9.5*s_),E(cx+11*s_,cy,11*s_,9.5*s_)])
        paint(im,E(cx,cy+22*s_,17*s_,3*s_),K,.6); paint(im,SG(cx,cy,cx,cy+21*s_,3*s_),K); paint(im,SG(cx,cy,cx,cy+21*s_,2*s_),BR)
        paint(im,q-1.2,K); paint(im,q,DG)
        paint(im,np.minimum.reduce([E(cx,cy-12*s_,11*s_,8*s_),E(cx-11*s_,cy-2.5*s_,7.5*s_,5.5*s_),E(cx+11*s_,cy-2.5*s_,7.5*s_,5.5*s_)]),GR)
        paint(im,np.minimum.reduce([E(cx,cy-15*s_,6*s_,3.4*s_),E(cx-11*s_,cy-4.6*s_,4*s_,2*s_),E(cx+11*s_,cy-4.6*s_,4*s_,2*s_)]),LI)
        for a,b in ((-6,-10),(6,-10),(-13,0),(13,0),(0,-1)):
            paint(im,E(cx+a*s_,cy+b*s_,3.4*s_,3.4*s_),K); paint(im,E(cx+a*s_,cy+b*s_,2.6*s_,2.6*s_),RD); paint(im,E(cx+a*s_-.7*s_,cy+b*s_-.8*s_,1,1),WH)
    for c in (27.5,227.5): tree(c,124,1.15)
    for c in (75.5,179.5): tree(c,130,.8)
    im[ty>=152]=0
    logo(im,'VOLT',58,10,6,[(0,CR),(.35,YE),(1,hx(3,1,0))]); logo(im,'ORCHARD',45,60,4,[(0,CR),(.4,LI),(1,GR)])
    return np.round(im)
OB=[('L0',7,6,2,3),('L1',10,6,2,3),('L2',13,6,2,3),('B0',5,11,4,4),('B1',13,11,4,4),('B2',9,15,4,4)]
OB+=[('T%d'%i,7+2*i,27,2,2) for i in range(4)]+[('V%d'%i,7+2*i,29,2,2) for i in range(4)]
OB+=[('S0',20,34,2,3),('S1',20,36,2,3),('S2',0,34,2,3),('S3',0,36,2,3),('RL',4,30,2,2),('RR',16,30,2,2),('KICK',0,42,3,2),('SPIN',19,28,3,3),
     ('SL0',4,39,4,9),('SL1',14,39,4,9),('MS',8,37,2,3),('MH',12,37,2,3),('CELL',9,25,4,3)]
OB=[('S0',20,34,2,2),('S1',20,36,2,2),('S2',0,34,2,2),('S3',0,36,2,2)]+[o for o in OB if o[0] not in('S0','S1','S2','S3')]
OB+=[('G%d'%i,6+2*i,35,2,2) for i in range(5)]      # goal pictures

def storm(p):                       # sunset purples turn to cold storm blues
    r_,g_,b_=p&3,p>>2&3,p>>4&3
    if r_==g_==b_ or b_==0 and not(r_>=2 and g_<=1 and 0): return p
    if g_>max(r_,1) or (r_==3 and g_>=2): return p
    return 0|max(g_,r_//2)<<2|max(b_,min(3,r_))<<4

def visitor(k):                    # two 16x16 frames of the thing that flies about
    r,m=new(); ax=np.abs(xx-7.5); put_(r,m,np.hypot((ax-(4.5 if k else 5)),yy-(5 if k else 8))<2.6,hx(2,2,2))
    put_(r,m,np.hypot(ax,(yy-8)/1.7)<2.7,K); put_(r,m,np.hypot(ax,yy-10.5)<(3.6 if k else 2.9),K); put_(r,m,np.hypot(ax,yy-10.5)<(2.9 if k else 2.2),YE); put_(r,m,np.hypot(ax,yy-5.5)<1.2,RD); return r,m
