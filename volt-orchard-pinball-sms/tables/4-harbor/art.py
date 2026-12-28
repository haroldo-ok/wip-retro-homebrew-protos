# Sky Harbor: art. An airship dock above the clouds on a bright morning, drawn with tools/kit.py.
LETTERS=('FLY','WIND','TC')        # lane letters, target letters, and the lamps for the mode and multiball
RULE=[hx(0,1,1),hx(0,2,2),CR]      # panel divider
S1=hx(0,1,3); S2=hx(0,2,3); S3=hx(1,2,3); S4=hx(2,3,3); WD=hx(2,1,0); WL=hx(3,2,1); TL=hx(0,2,2); DT=hx(0,1,1); CO=hx(3,1,1)
THEME.update(edge=CR,body=hx(3,1,0),deep=MR, rail=OR,tie=MR, block=WD,block2=MR,cap=WL, sling=CO,sling_in=DR,sling_on=OR,
  target=CO,target_edge=WH, side=OR,side_on=LI, lamp=YE,letter=YE,arrow=YE,mode=OR,multi=CO, flip=RD,flip_hi=CR,flip_pin=RD,
  gate=RD,wedge=RD,wedge_in=MR,apron=RD,apron2=WH,apron_in=WD,lane=S1,spin=RD,spin_hi=YE)
flip_art=kit_flip
def puff(im,x,y,s,flat=True):
    q=np.minimum.reduce([ell(x,y,14*s,5*s),ell(x-7*s,y-3.5*s,7*s,5*s),ell(x+7*s,y-3.5*s,7*s,5*s),ell(x,y-6*s,8*s,6*s)])
    if flat: q=np.maximum(q,Y-y-3*s)
    paint(im,q-.7,S2); paint(im,q,S4); paint(im,np.maximum(q,np.roll(q,-3,0)+0),WH)
def ship(im,x,y,s,c,lit=True):     # a little airship
    paint(im,ell(x,y,13*s+1,5.6*s+1),K); paint(im,ell(x,y,13*s,5.6*s),c); paint(im,ell(x,y-1.7*s,10.5*s,2.6*s),WH,.55)
    paint(im,np.maximum(np.abs(X-x)-3.6*s,np.abs(Y-y-7.4*s)-1.6*s),K); paint(im,np.maximum(np.abs(X-x)-2.8*s,np.abs(Y-y-7.4*s)-.9*s),YE if lit else BR)
def background():
    im=dith(grad([(0,(0,.75,2.6)),(90,(0,1.3,3)),(190,(.4,1.9,3)),(290,(1.3,2.4,3)),(330,(1.2,2.2,3)),(424,(0,1.3,2.6))],Y),Yi,Xs)
    # the sun and its rings behind the lanes
    r=np.hypot(X-88,Y-32); 
    for q,c in ((17,S3),(13,hx(3,3,1)),(9.5,YE)): paint(im,r-q,c)
    paint(im,r-6.5,CR)
    for i in (-1,1): puff(im,88+i*56,60,.8); puff(im,88+i*30,86,.7); puff(im,88+i*66,150,.8)
    for i in (-1,1): ship(im,88+i*46,268,.95,CO if i<0 else CO)
    # a sea of clouds with a wooden pier running through it
    for y,s,c in ((300,14,S4),(312,16,WH)):
        w=y-3*np.abs(np.cos((X-88)*math.pi/s)); m=(Y>=w)&(Y<352); im[m]=c; paint(im,np.where(Y<y+4,np.abs(Y-w)-.7,9),S2)
    gd=dith(grad([(312,(2.6,3,3)),(336,(1.6,2.6,3)),(372,(.6,1.8,3)),(424,(0,.8,2.4))],Y),Yi,Xs); m=Y>=316; im[m]=gd[m]
    hw=13+(Y-318)*.28; m=(np.abs(X-88)<hw)&(Y>=318)&(Y<392); im[m]=np.where((Yi%5==4)[...,None],MR,np.where((Yi%5==0)[...,None],WL,WD))[m]
    paint(im,np.where((Y>=318)&(Y<392),np.abs(np.abs(X-88)-hw)-1.1,9),K); paint(im,np.where((Y>=317)&(Y<393),np.abs(Y-392)-1,9)+np.where(np.abs(X-88)<hw,0,9),K)
    # a wind rose painted on the boards
    q=np.hypot(X-88,Y-352); paint(im,q-13,K); paint(im,q-12,TL); paint(im,q-9.6,CR)
    for a in range(0,360,45):
        c_,s_=math.sin(math.radians(a)),-math.cos(math.radians(a)); L=9.5 if a%90==0 else 6; u=(X-88)*c_+(Y-352)*s_; v=np.abs((X-88)*s_-(Y-352)*c_)
        paint(im,np.maximum(v-(L-u)*.28,-u),RD if a%90==0 else TL)
    paint(im,q-1.6,YE); return im
def fruit(im,x,y,kind,on):          # balloon, propeller, compass
    r=np.hypot(X-x,Y-y); th=np.arctan2(Y-y,X-x)
    paint(im,np.hypot(X-x,Y-y-2)-14.5,K,.45); paint(im,r-14.8,K); ring=[CO,OR,TL][kind]
    paint(im,r-14,WH if on else ring); paint(im,np.maximum(r-14,-(np.hypot(X-x,Y-y-2)-14)),WH); paint(im,r-11.2,YE if on else K); paint(im,r-10.4,S1 if not on else S3)
    if kind==0:
        q=np.minimum(ell(x,y-2,7.4,7),np.maximum(np.abs(X-x)-(5.6-(Y-y-2)*.75),np.abs(Y-y-4)-3)); paint(im,q-.6,K); paint(im,q,RD if not on else OR)
        paint(im,np.maximum(q,np.abs(X-x)-2.2),YE if not on else WH); paint(im,np.maximum(np.abs(X-x)-2.2,np.abs(Y-y-8.4)-1.4),WD)
    elif kind==1:
        q=r-(2.6+7.4*np.abs(np.cos(th*1.5+(.8 if on else 0)))**1.4); paint(im,q-.7,K); paint(im,q,CR if not on else WH); paint(im,r-3.4,K); paint(im,r-2.4,RD)
    else:
        paint(im,r-9,CR if not on else WH)
        for a in range(0,360,90): c_,s_=math.cos(math.radians(a)),math.sin(math.radians(a)); paint(im,ell(x+c_*7,y+s_*7,1.1,1.1),K)
        c_,s_=math.sin(.7+on),-math.cos(.7+on); u=(X-x)*c_+(Y-y)*s_; v=np.abs((X-x)*s_-(Y-y)*c_)
        paint(im,np.maximum(v-(7-np.abs(u))*.36,-u),RD); paint(im,np.maximum(v-(7-np.abs(u))*.36,u),S1); paint(im,r-1.3,YE)
def goal_art(im,i,on):              # one more airship at the dock
    x=56+16*i; c=(RD,OR,YE,TL,CO)[i] if on else hx(1,1,2)
    paint(im,ell(x,286.5,7.4,4.6),K); paint(im,ell(x,286.5,6.5,3.7),c); paint(im,ell(x-.6,285.2,4.6,1.3),WH if on else S3); paint(im,np.maximum(np.abs(X-x)-3,np.abs(Y-292)-1.7),K); paint(im,np.maximum(np.abs(X-x)-2,np.abs(Y-292)-.8),YE if on else DK)
def table(on,spin):
    im=background(); kit_shadow(im)
    leaf=(outer[0]<-5)&(Y<96)      # rope netting outside the arch
    kit_blocks(im)
    # the dock's cup, open at the top, and a striped awning on the front
    m=box(72,176,104,195)<0; im[m]=np.where((Xi%8==7)[...,None],K,MR)[m]; kit_hole(im,on)
    m=(box(54,212,122,220)<0); im[m]=np.where((((Xs-52)//6)%2==0)[...,None],CO,WH)[m]; paint(im,np.where(np.abs(X-88)<35,np.abs(Y-220.5)-.6,9),K)
    kit_ramps(im); kit_parts(im,on,spin)
    im[leaf]=DT; im[leaf&(((Xi+Yi)%8==0)|((Xs*1-Yi)%8==0))]=WL; im[leaf&(((Xi+Yi)%8==1))]=MR
    for i in range(3): fruit(im,*BUMP[i],i,on)
    for i in range(5): goal_art(im,i,on)
    return np.round(im)
OB=kit_boxes()
def title():
    im=dith(grad([(0,(0,.7,2.6)),(70,(.4,1.8,3)),(130,(2,2.8,3))],ty),ty,tx)
    r=np.hypot(tx-196,ty-88)
    for q,c in ((30,hx(2,3,3)),(22,hx(3,3,2)),(16,YE)): paint(im,r-q,c)
    def cl(x,y,s_,c=WH,h=S4):
        q=np.minimum.reduce([E(x,y,26*s_,8*s_),E(x-12*s_,y-6*s_,12*s_,9*s_),E(x+11*s_,y-7*s_,13*s_,10*s_),E(x,y-10*s_,11*s_,9*s_)]); paint(im,q-.8,S2); paint(im,q,h); paint(im,np.maximum(q,np.roll(q,-5,0)),c)
    cl(30,112,.8); cl(232,118,.7)
    # the airship
    x,y=112,100
    paint(im,E(x,y,59,21),K); paint(im,E(x,y,57.6,19.6),RD)
    for k,c in ((13.5,CO),(6.5,CR),(-1.2,CO)): m=(E(x,y,57.6,19.6)<0)&(ty<y-19.6+19.6*2*(1-(k+19.6)/39.2)+0); 
    im[(E(x,y,57.6,19.6)<0)&(ty<y+6)]=OR; im[(E(x,y,57.6,19.6)<0)&(ty<y-1)]=CR; im[(E(x,y,57.6,19.6)<0)&(ty<y-9)]=WH
    for k in (-34,-17,0,17,34): w=np.abs((tx-x)-k*np.sqrt(np.maximum(0,1-((ty-y)/19.6)**2)))-.5; paint(im,np.where(E(x,y,57.6,19.6)<0,w,9),K,.7)
    for s_ in (-1,1): q=np.maximum(np.abs(tx-(x-54))-9,np.abs(ty-(y+s_*(12+(x-54-tx)*.5)))-4); paint(im,q-1,K); paint(im,q,CO)
    g=np.maximum(np.abs(tx-x)-19+np.maximum(0,ty-130)*.8,np.abs(ty-129)-5); paint(im,g-1.2,K); paint(im,g,WD)
    for k in range(5): paint(im,np.maximum(np.abs(tx-x-(k-2)*7)-2,np.abs(ty-128)-1.8),YE)
    for k in (-14,14): paint(im,SG(x+k,118,x+k*.8,124,.6),K)
    paint(im,E(x-24,129,1.6,8),K); paint(im,E(x-24,129,.8,7),CR)
    for a,b,c in ((10,146,1),(60,150,1.05),(118,152,1.1),(178,150,1.05),(236,147,1)): cl(a,b,c)
    im[ty>=152]=0
    logo(im,'SKY',83,8,5,[(0,WH),(.4,YE),(1,hx(3,1,0))]); logo(im,'HARBOR',56,46,4,[(0,WH),(.4,CR),(1,OR)]) 
    return np.round(im)
def storm(p):                      # tailwind: the blue morning turns to a golden evening
    r_,g_,b_=p&3,p>>2&3,p>>4&3
    if r_==g_==b_ or b_<=r_ or b_<2: return p
    return min(3,b_)|min(3,max(g_,1) if g_<3 else 2)<<2|max(0,g_-1)<<4
def visitor(k):                    # a gull
    r,m=new(); ax=np.abs(xx-7.5); w=(8-ax*.75) if k else (5+ax*.55)
    for t,c in ((2.4,K),(1.4,WH)): put_(r,m,(np.abs(yy-w)<t)&(ax<7.6)&(ax>.5),c)
    put_(r,m,np.hypot(ax,(yy-8)/1.3)<3,K); put_(r,m,np.hypot(ax,(yy-8)/1.3)<2.1,WH); put_(r,m,(ax<1)&(yy>=11)&(yy<13),OR); return r,m
