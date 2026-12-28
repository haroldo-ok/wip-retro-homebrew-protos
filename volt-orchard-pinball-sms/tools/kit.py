# The drawing kit (run by art.py): paints every standard part of a table where layout.txt puts it,
# in the colours of a THEME, so a table made in the editor draws itself. A table's art.py supplies
# the background, the bumpers and anything special. tables/4-harbor/art.py is a complete example.
THEME=dict(edge=YE,body=BR,deep=MR, rail=CY,tie=hx(1,1,2), block=hx(2,1,1),block2=MR,cap=YE,
           sling=RD,sling_in=DR,sling_on=YE, target=CY,target_edge=CR, side=RD,side_on=LI,
           lamp=LI,letter=CY,arrow=LI,kick=RD,mode=PK,multi=CY, flip=OR,flip_hi=YE,flip_pin=RD,
           gate=CY,wedge=OR,wedge_in=MR,apron=YE,apron2=K,apron_in=MR,lane=hx(1,1,2),spin=OR,spin_hi=YE,hole=OR)
def kit_flip(base,i,at=None,right=True):
    c=THEME; im=base.copy(); a=fang[i]; dx,dy=FL*math.cos(a),FL*math.sin(a); x,y=at or PIV
    if at and right: dx=-dx
    f=lambda k:seg(x,y,x+dx,y+dy,4.5+k,3+k)
    paint(im,f(.9),K); paint(im,f(0),c['flip']); paint(im,f(-1),c['flip_hi']); paint(im,seg(x,y-1.2,x+dx,y+dy-1.2,2,1),WH,.8)
    paint(im,np.hypot(X-x,Y-y)-2,c['flip_pin']); return np.round(im)
def lane_x(): return [int(round((v[0]+v[1]+1)/16))*8 for k,v in LAY.sensor if k in('lane1','lane2','lane3')]
def lane_y(): return int(round((LAY.sensor[[k for k,_ in LAY.sensor].index('lane1')][1][2]+6)/4))*4
def ramp_lamp(k):                  # the arrow below a ramp entrance: centre on the 8-pixel grid
    x,y=RAMP[k][0]; return int(round(x/8))*8, int(round((y+22)/8))*8
def spin_y(): v=dict(LAY.sensor)['loop_right']; return int(round((v[2]+v[3]+1)/16))*8-4
def kit_shadow(im):
    sh=np.minimum.reduce([U(rails),U(slingW)]+([U(NAMES['wedge'])] if 'wedge' in NAMES else [])); paint(im,np.roll(np.roll(sh,3,0),0,1),K,.45)
def kit_blocks(im):                # every shape except wedges: a lit top edge over horizontal boards
    c=THEME
    for n,l in NAMES.items():
        if n=='wedge' or not any(s[0]==n and s[1]=='shape' for s in LAY.solid): continue
        for q in l:
            d_=q[0]; paint(im,d_-.8,K); m=d_<0; im[m]=np.where((Yi%6==5)[...,None],K,np.where((Yi%6==0)[...,None],c['cap']*.6+c['block']*.4,c['block']))[m]
            paint(im,np.maximum(d_,-(np.roll(d_,3,0))),c['cap']); paint(im,np.abs(d_)-.5,K,.8)
def kit_hole(im,on):
    c=THEME; x,y=LAY.hole; paint(im,ell(x,y,13,7),K); paint(im,ell(x,y,11,5.6),c['hole'] if on else c['hole']*.34); paint(im,ell(x,y+.5,8,3.6),K)
def kit_ramps(im,order=(0,1)):
    c=THEME
    for k in order:
        pd,pl=raildist(RAMP[k],X); y0=RAMP[k][0][1]; x0=RAMP[k][0][0]; mk=Y<324
        paint(im,np.where(mk&(np.abs(X-x0)<9)&(Y<y0+2)&(Y>y0-20),pd-6.8,99),K,.75)
        paint(im,np.where(mk&(np.abs((pl%8)-4)<.9),pd-6.2,99),c['tie'])
        for q,o in ((K,1.7),(c['rail'],.95)): paint(im,np.where(mk,np.abs(pd-6)-o,99),q)
        paint(im,np.where(mk,np.abs(pd-5.7)-.35,99),WH)
def kit_parts(im,on,spin):
    c=THEME
    for q in [U(rails)]+[q[0] for s,q in zip(LAY.solid,solid) if s[1]=='rod']: paint(im,q-.4,K); paint(im,q+.2,GY); paint(im,q+1.1,WH)
    if 'wedge' in NAMES: q=U(NAMES['wedge']); paint(im,q-.5,K); paint(im,q+.4,WH); paint(im,q+1.6,c['wedge']); paint(im,q+3.2,c['wedge_in'])
    q=U(slingW); paint(im,q-.6,K); paint(im,q+.4,YE if on else WH); paint(im,q+1.8,K); paint(im,q+2.6,c['sling_on'] if on else c['sling_in']); paint(im,q+4.2,YE if on else c['sling'])
    # side walls
    d_=-U([outer,lanewall]); p8=((Xi+(Yi//4%2)*4)%8==0)|(Yi%4==3); wc=np.where(p8[...,None],K,c['deep']); im[d_>0]=wc[d_>0]
    paint(im,np.where(d_>-.6,-d_,99),c['body']); im[d_>4.6]=wc[d_>4.6]
    paint(im,np.abs(d_-1.0)-.9,c['edge']); paint(im,np.abs(d_-2.4)-.6,c['body']); paint(im,np.abs(d_-4.3)-.5,K)
    for q in (gate,gate2): paint(im,q[0]-.7,K); paint(im,q[0]+.1,c['gate'])
    ap=box(6.5,424,169,460); ho=np.abs(X-88)<27; im[ap<0]=K; m=(ap<0)&~ho; im[m]=np.where(((Xs+Yi)%8<4)[...,None],c['apron'],c['apron2'])[m]
    m=(ap<0)&~ho&(Y>=430); im[m]=np.where((Yi%6==5)[...,None],K,c['apron_in'])[m]
    # lamps
    for x,ch in zip(lane_x(),LETTERS[0]): insert(im,x,lane_y(),ch,on,c['lamp'])
    for (x,y),ch in zip(target,LETTERS[1]): insert(im,x+8,y+13,ch,on,c['letter'])
    for k in (0,1): arrow(im,*ramp_lamp(k),on,c['arrow'])
    arrow(im,13,344,on,c['kick']); insert(im,72,308,LETTERS[2][0],on,c['mode']); insert(im,104,308,LETTERS[2][1],on,c['multi'])
    # targets, spinner, launch lane
    for q,(x,y) in zip(drop,target):
        q=q[0]
        if on: paint(im,np.maximum(q,Y-y+1)+1,DK)
        else: paint(im,q-.4,K); paint(im,q+.5,c['target_edge']); paint(im,np.maximum(q+1.2,y-.5-Y),c['target'])
    for i in range(4):
        b=(X<170)&(X>=6); q=np.where(b,stand[i][0],99); paint(im,q-.4,K); paint(im,q+.4,WH); paint(im,q+1.3,c['side_on'] if on else c['side'])
    m=(X>152)&(X<169); s=spin_y()+4
    if spin: paint(im,np.where(m,np.abs(Y-s)-.9,99),WH)
    else: paint(im,np.where(m,np.abs(Y-s)-3.6,99),K); paint(im,np.where(m,np.abs(Y-s)-2.7,99),c['spin']); paint(im,np.where(m,np.abs(Y-s+1.5)-.8,99),c['spin_hi'])
    ln=(X>=173)&(X<185.5)&(Y>=98)&(Y<417); im[ln]=K; im[ln&(np.abs(X-179.5)<1)&(Yi%8<4)]=c['lane']
    im[(X>=173)&(X<186)&(Y>=424)]=K
def kit_boxes():                   # which 8x8 cells each changing part covers
    o=[('S0',20,34,2,2),('S1',20,36,2,2),('S2',0,34,2,2),('S3',0,36,2,2),('KICK',0,42,3,2),('SL0',4,39,4,9),('SL1',14,39,4,9),('MS',8,37,2,3),('MH',12,37,2,3),('SPIN',19,(spin_y()+4)//8-1,3,3)]
    o+=[('L%d'%i,x//8-1,(lane_y()-8)//8,2,3 if lane_y()%8 else 2) for i,x in enumerate(lane_x())]
    o+=[('B%d'%i,x//8-2,y//8-2,4,4) for i,(x,y) in enumerate(BUMP)]
    for i,(x,y) in enumerate(target): o+=[('T%d'%i,x//8,(y-11)//8,2,2),('V%d'%i,x//8,(y-11)//8+2,2,2)]
    for k,n in enumerate(('RL','RR')): x,y=ramp_lamp(k); o.append((n,x//8-1,y//8-1,2,2))
    x,y=LAY.hole; a,b=(x-13)//8,(y-7)//8; o.append(('CELL',a,b,(x+13)//8-a+1,(y+7)//8-b+1))
    return [tuple(int(v) if not isinstance(v,str) else v for v in q) for q in o]+[('G%d'%i,6+2*i,35,2,2) for i in range(5)]
