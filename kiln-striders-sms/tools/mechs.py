"""Four original machines and the final boss. +z = forward, +x = right, ~3.2 units tall.
materials: 0 dark metal,1 light metal,2 primary paint,3 accent,4 glow"""
from mesh import *
POSES={ # legs: (Ldz,Ldy,Ldx),(Rdz,Rdy,Rdx); roll,pitch,bob,arm(0 rest,1 aim,2 swing)
'idle':((0,0,0),(0,0,0),0,.04,0,0),
'walkA':((.5,0,0),(-.5,.22,0),.03,.08,-.05,0),
'walkB':((-.5,.22,0),(.5,0,0),-.03,.08,-.05,0),
'lean':((.1,.1,-.25),(-.1,.45,-.35),-.28,.12,-.18,0),
'dash':((-.5,.35,0),(-.75,.5,0),0,.42,-.25,0),
'jump':((.25,.55,0),(-.35,.3,0),0,.02,.12,0),
'fire':((.35,0,0),(-.35,0,0),0,-.06,-.08,1),
'melee':((.6,0,0),(-.55,0,0),.12,.25,-.15,2),
'hit':((-.2,0,-.1),(.2,.1,.1),.2,-.3,-.2,0),
'guard':((.3,0,-.1),(-.35,0,.1),0,.16,-.25,3),
'super':((.1,0,-.2),(-.1,0,.2),0,-.12,.05,4)}
def mech(kind,pose):
    L_,R_,roll,pitch,bob,arm=POSES[pose];b=Mesh();legs=Mesh()
    hipy=[1.12,1.0,1.55,1.5,1.25][kind]+bob
    def leg(sx,o):
        dz,dy,dx=o
        if kind==0: # stout reverse-knee
            h=V(sx*.42,hipy,0);k=V(sx*.62+dx*.5,.62+dy*.8+bob*.5,-.38+dz*.4);a=V(sx*.6+dx,.18+dy,.02+dz)
            legs.ball(h,.2,0,8,5);legs.rod(h,k,.17,.13,1,8);legs.rod(k,a,.2,.25,2,8);legs.box(a+V(0,-.08,.12),(.42,.2,.8),0,(.7,.6))
        elif kind==1: # short column legs, 2 pairs
            for zz,ph in((.42,1),(-.42,-1)):
                h=V(sx*.55,hipy-.1,zz*.8);a=V(sx*.82+dx,.2+max(0,dy*(ph>0)),zz+dz*ph*.55)
                legs.rod(h,a,.2,.17,1,8);legs.rod(a,a-V(0,.2,0),.24,.34,2,8,0)
        elif kind==3: # QUERN rides one big wheel: struts only, wheel added once
            h=V(sx*.42,hipy,0);a=V(sx*.36+dx*.4,.85+dy*.5,dz*.15);legs.rod(h,a,.12,.12,1,7);legs.ball(a,.17,3,8,5)
            if sx<0:
                c=V(dx*.4,.85+dy*.5,dz*.15);n=14;R=.78
                for j in range(n):
                    t0,t1=j*2*np.pi/n,(j+1)*2*np.pi/n;p=lambda t:c+V(0,np.sin(t)*R,np.cos(t)*R);legs.rod(p(t0),p(t1),.2,.2,0 if j%2 else 2,6)
                for j in range(3):
                    t=j*np.pi/3+dz;legs.rod(c-V(0,np.sin(t)*R,np.cos(t)*R),c+V(0,np.sin(t)*R,np.cos(t)*R),.07,.07,1,5)
        elif kind==4: # FURNACE LORD: heavy splayed tripod
            for x,z in(((sx*.75,.35),) if sx>0 else ((sx*.75,.35),(0,-.8))):
                h=V(x*.7,hipy,z*.7);a=V(x*1.15+dx,.16+dy*.6,z*1.2+dz*.6);k=(h+a)/2+V(x*.25,.25,z*.2)
                legs.rod(h,k,.22,.18,0,7);legs.rod(k,a,.18,.26,2,7);legs.box(a-V(0,.04,0),(.46,.22,.5),1,(.6,.6))
        else: # stilts
            h=V(sx*.3,hipy,0);k=V(sx*.42+dx*.5,.95+dy*.7+bob*.5,-.42+dz*.5);a=V(sx*.36+dx,.12+dy,.05+dz)
            legs.ball(h,.15,3,8,5);legs.rod(h,k,.13,.08,2,7);legs.rod(k,a,.07,.12,1,7);legs.box(a+V(0,-.04,.18),(.22,.14,.8),2,(.6,.5),(0,-.1))
    leg(-1,L_);leg(1,R_)
    if kind==0: # EMBERJACK: a walking boiler with a forge hammer
        b.rod((0,-.05,0),(0,.35,0),.42,.66,0,12);b.rod((0,.35,0),(0,1.2,0),.68,.68,2,12);b.rod((0,.62,0),(0,.74,0),.72,.72,3,12)
        b.ball((0,1.2,0),.68,1,12,5,.75,0);b.box((0,1.33,.52),(.62,.13,.25),4)
        for x in(-.3,.3):b.rod((x,.7,-.62),(x,2.0,-.72),.14,.17,0,8,4)
        b.box((0,.8,-.62),(.8,.7,.24),1)
        for x in(-.85,.85):b.ball((x,1.0,0),.27,1,8,6)
        if arm==2:h=V(-.35,.75,1.25)
        elif arm==1:h=V(-1.0,.35,.3)
        elif arm==3:h=V(-.6,1.0,.95)
        elif arm==4:h=V(-1.0,1.75,.1)
        else:h=V(-1.08,.25,.2)
        b.rod((-.85,1,0),h,.13,.13,0,8);b.box(h+V(0,-.1,.12),(.5,.42,.85),3);b.box(h+V(0,-.1,.12),(.56,.2,.5),0)
        if arm==4:g=V(1.0,1.6,.3)
        elif arm==3:g=V(.55,.95,.95)
        elif arm:g=V(.95,.85,1.0)
        else:g=V(1.05,.42,.75)
        e=V(1.0,.6,.1);b.rod((.85,1,0),e,.13,.13,0,8);b.rod(e,g,.2,.16,1,8);b.rod(g,g+norm(g-e)*.3,.2,.2,0,8,4)
    elif kind==1: # COBBLE: a four-legged kiln carrying a mortar
        b.box((0,.2,0),(1.5,.5,1.5),0,(1.1,1.1));b.box((0,.68,0),(1.95,.5,1.8),2,(.72,.7));b.box((0,.98,0),(1.2,.16,1.15),1,(.85,.85))
        b.box((0,.45,.86),(.9,.2,.25),4);b.box((0,.66,.9),(1.1,.16,.3),3)
        t={1:1.15,4:.1}.get(arm,.75);q=V(0,1.0,-.15);e=q+V(0,.95,t)*(.95)
        b.ball(q,.42,1,10,6);b.rod(q,e,.3,.36,3,10,0);b.rod(e-norm(e-q)*.16,e+norm(e-q)*.03,.43,.43,0,10,4)
        for sx in(-1,1):
            z=1.0 if arm in(2,3) else .25;b.box((sx*1.15,.55+(.3 if arm==4 else 0),z),(.22,.85,1.0),1,(1,.6));b.box((sx*1.28,.6,z),(.1,.4,.5),3)
        b.rod((-.4,.9,-.7),(-.4,1.6,-.85),.12,.14,0,8,4);b.rod((.4,.9,-.7),(.4,1.6,-.85),.12,.14,0,8,4)
    elif kind==3: # QUERN: millstone body on one wheel, a grindstone in each hand
        b.rod((0,-.1,0),(0,.15,0),.5,.72,0,12);b.rod((0,.15,0),(0,.5,0),.86,.86,1,14);b.rod((0,.27,0),(0,.38,0),.9,.9,3,14);b.rod((0,.5,0),(0,.72,0),.8,.45,2,12)
        b.ball((0,.72,0),.36,2,10,5,.9,0);b.box((0,.86,.27),(.4,.1,.2),4);b.rod((0,1.0,0),(0,1.35,-.1),.05,.02,1,5)
        for sx in(-1,1):
            f=[V(sx*1.12,-.25,.25),V(sx*.75,.25,.95),V(sx*(.25 if sx<0 else 1.0),.2,1.1 if sx<0 else .3),V(sx*.4,.3,.95),V(sx*.95,1.0,.1)][arm]
            s_=V(sx*.8,.3,0);b.rod(s_,f,.11,.11,0,7);ax=norm(f-s_)*.12;b.rod(f-ax,f+ax,.36,.36,1,10);b.rod(f-ax*1.4,f+ax*1.4,.15,.15,4,7)
    elif kind==4: # FURNACE LORD: a crowned furnace with an open mouth and tongs for hands
        b.rod((0,-.15,0),(0,.3,0),.55,.85,0,10);b.rod((0,.3,0),(0,1.05,0),.85,.72,2,10);b.rod((0,.95,0),(0,1.1,0),.8,.8,3,10)
        b.box((0,.55,.72),(.95,.6,.3),0);b.box((0,.55,.86),(.72,.4,.12),4)
        for i in range(5):
            t=i*2*np.pi/5+np.pi/2;x,z=np.cos(t)*.55,np.sin(t)*.55;b.rod((x,1.05,z),(x*1.25,1.75 if i else 2.05,z*1.25),.13,.17,1 if i%2 else 3,7,4)
        b.ball((0,1.1,0),.4,0,8,4,1,0);b.box((0,1.28,.36),(.45,.1,.12),4)
        for sx in(-1,1):
            f=[V(sx*1.15,.1,.5),V(sx*.8,.7,1.1),V(sx*(.3 if sx<0 else 1.1),.6,1.25 if sx<0 else .3),V(sx*.45,.75,1.1),V(sx*1.05,1.6,.2)][arm]
            s_=V(sx*.85,.85,0);e=(s_+f)/2+V(sx*.2,-.1,0);b.ball(s_,.25,3,8,5);b.rod(s_,e,.14,.14,0,7);b.rod(e,f,.17,.2,2,7);d=norm(f-e)
            for q in(-1,1):b.rod(f+V(q*.14,0,0),f+d*.42+V(q*.05,0,0),.09,.05,1,5)
    else: # HERON: stilt-legged glazer with ring fans and a long beak
        b.box((0,.05,0),(.42,.3,.42),0);b.box((0,.5,0),(.55,.7,.5),2,(1.55,1.2));b.box((0,.62,.3),(.4,.35,.2),3)
        b.rod((0,.85,0),(0,1.12,.05),.12,.12,0,7);b.box((0,1.25,.1),(.36,.3,.45),1,(.7,.7));b.rod((0,1.23,.25),(0,1.12,.95),.13,.02,3,6);b.box((0,1.3,.31),(.34,.08,.08),4)
        for sx in(-1,1):
            c=V(sx*.92,.95,-.25);n=20
            for j in range(10):
                a0,a1=j*2*np.pi/10,(j+1)*2*np.pi/10
                b.rod(c+.42*V(np.cos(a0),np.sin(a0),0),c+.42*V(np.cos(a1),np.sin(a1),0),.1,.1,2,6)
            for a in(.4,.4+np.pi/3,.4+2*np.pi/3):b.rod(c-.4*V(np.cos(a),np.sin(a),0),c+.4*V(np.cos(a),np.sin(a),0),.05,.05,1,5)
            b.ball(c,.13,4,8,5);b.rod((sx*.4,.8,0),c,.09,.09,0,6)
        s=V(.55,.6,.1);h=[V(.7,.1,.35),V(.6,.55,.6),V(.2,.6,.9),V(.1,.7,.7),V(.75,1.2,.2)][arm];d=[V(0,-.35,1),V(0,.05,1),V(-.35,.1,1),V(-1,.5,.2),V(.1,1,.1)][arm];d=norm(d)
        b.rod(s,h,.09,.09,1,7);b.rod(h-d*.4,h+d*.75,.07,.1,0,7);b.rod(h+d*.75,h+d*1.35,.13,.01,4,7)
        b.rod((-.55,.6,.1),(-.7,.05,.2),.09,.09,1,7);b.box((-.78,.1,.25),(.12,.7,.45),3,(1,.4))
    b.xform(rotZ(roll)@rotX(pitch),(0,hipy,0));return b.join(legs).pack()
def view(m,yaw,elev,ppu,W=64,H=80,ss=4,foot=70):
    """orthographic-ish sprite render; yaw 0 = seen from behind. returns mat,light,depth [H*ss,W*ss]"""
    R=rotY(-yaw);x=((np.arange(W*ss)+.5)/ss-W/2)/ppu;y=(foot-(np.arange(H*ss)+.5)/ss)/ppu
    X,Y=np.meshgrid(x,y);ce,se=np.cos(elev),np.sin(elev);d=V(0,-se,ce);u=V(0,ce,se)
    # perspective: camera 10 units back
    D=d*10+X[...,None]*V(1,0,0)+Y[...,None]*u;O=np.tile(-d*10,(X.size,1));D=D.reshape(-1,3);D/=np.linalg.norm(D,axis=1,keepdims=True)
    sun=rotY(yaw)@V(-.55,.9,-.45);M=R.T
    a,l,t=m.shade(O@M.T,D@M.T,sun);sh=(H*ss,W*ss);return a.reshape(sh),l.reshape(sh),t.reshape(sh)
def sprite(m,yaw,elev,ppu,ramps,W=64,H=80,foot=70,ss=4,edge=True):
    a,l,t=view(m,yaw,elev,ppu,W,H,ss,foot);out=np.zeros((H,W),np.uint8)
    idx=np.zeros(a.shape,int)
    for k,r in enumerate(ramps):
        q=np.clip((l*1.12*len(r)).astype(int),0,len(r)-1);idx=np.where(a==k,np.array(r)[q],idx)
    B=idx.reshape(H,ss,W,ss).transpose(0,2,1,3).reshape(H*W,ss*ss)
    cnt=np.stack([(B==c).sum(1) for c in range(16)],1);cov=ss*ss-cnt[:,0];cnt[:,0]=0
    out=np.where(cov>=ss*ss*.45,cnt.argmax(1),0).reshape(H,W).astype(np.uint8)
    if edge:
        z=np.where(a>=0,t,99).reshape(H,ss,W,ss).min((1,3));p=np.pad(z,1,constant_values=99)
        near=np.minimum(np.minimum(p[:-2,1:-1],p[2:,1:-1]),np.minimum(p[1:-1,:-2],p[1:-1,2:]))
        out=np.where((out>0)&(z-near>.45)&(z<98),1,out)
    return out.astype(np.uint8)
