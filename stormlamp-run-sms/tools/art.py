"""Drawn animation for STORMLAMP RUN, in the manner of adult 1990s cel animation:
realistic proportions, one hard light, heavy blacks, muted stock.
Original cast: Tavi Oduya (courier), Bram (keeper), the Dredge (salvage machine)."""
import cairocffi as cairo,numpy as np,math,random
from math import sin,cos,pi
W,H=256,88
INK,B1,B2,B3,SK,SD,RIM,HR,HL,WH,JK,JD,ST,LT,GY,RD=range(16)
class G:
    def __init__(s,base=None):
        s.s=cairo.ImageSurface(cairo.FORMAT_RGB24,W,H);s.c=cairo.Context(s.s);s.c.set_antialias(cairo.ANTIALIAS_NONE)
        s.c.set_line_join(cairo.LINE_JOIN_ROUND);s.c.set_line_cap(cairo.LINE_CAP_ROUND)
        if base is not None:
            b=np.frombuffer(s.s.get_data(),np.uint8).reshape(H,-1,4);b[:,:W,2]=base*16+8;s.s.mark_dirty()
    def col(s,i): s.c.set_source_rgb((i*16+8)/255,0,0)
    def out(s):
        s.s.flush();return (np.frombuffer(s.s.get_data(),np.uint8).reshape(H,-1,4)[:,:W,2]>>4).copy()
    def fin(s,f,o=INK,w=2):
        if f is not None: s.col(f);(s.c.fill_preserve if o is not None else s.c.fill)()
        if o is not None: s.col(o);s.c.set_line_width(w);s.c.stroke()
    def poly(s,p,f,o=INK,w=2,close=True):
        s.c.move_to(*p[0]);[s.c.line_to(*q) for q in p[1:]]
        if close:s.c.close_path()
        s.fin(f,o,w)
    def blob(s,p,f,o=INK,w=2,close=True):   # smooth closed curve through points
        n=len(p);s.c.move_to(*p[0])
        for i in range(n if close else n-1):
            a=p[(i-1)%n] if close or i else p[0];b=p[i];c=p[(i+1)%n];d=p[(i+2)%n] if close or i+2<n else p[-1]
            s.c.curve_to(b[0]+(c[0]-a[0])/6,b[1]+(c[1]-a[1])/6,c[0]-(d[0]-b[0])/6,c[1]-(d[1]-b[1])/6,*c)
        if close:s.c.close_path()
        s.fin(f,o,w)
    def ell(s,x,y,rx,ry,f,o=INK,w=2,a0=0,a1=2*pi,rot=0):
        s.c.save();s.c.translate(x,y);s.c.rotate(rot);s.c.scale(max(rx,.1),max(ry,.1));s.c.arc(0,0,1,a0,a1);s.c.restore();s.fin(f,o,w)
    def line(s,p,o=INK,w=2,smooth=False): (s.blob if smooth else s.poly)(p,None,o,w,close=False)
    def bg(s,i): s.col(i);s.c.paint()

    # ---- helpers for the realistic figures
    def path(s,p):
        n=len(p);s.c.new_path();s.c.move_to(*p[0])
        for i in range(n):
            a=p[i-1];b=p[i];c=p[(i+1)%n];d=p[(i+2)%n];s.c.curve_to(b[0]+(c[0]-a[0])/6,b[1]+(c[1]-a[1])/6,c[0]-(d[0]-b[0])/6,c[1]-(d[1]-b[1])/6,*c)
        s.c.close_path()
def E(x,y,rx,ry,n=14): return [(x+rx*cos(i*2*pi/n),y+ry*sin(i*2*pi/n)) for i in range(n)]
# expression: lid opening, iris size, brow inner, brow outer, mouth
EXP={'calm':(.72,1,0,0,'shut'),'talk':(.75,1,0,0,'talk'),'hard':(.52,1,.09,-.02,'shut'),'shock':(1.35,.72,-.1,-.05,'gasp'),
 'wry':(.6,1,.02,-.05,'wry'),'closed':(0,1,-.03,.02,'shut'),'wince':(.0,1,.1,.03,'grit'),'grit':(.55,1,.1,-.03,'grit')}
def eye(g,m,k,x,y,w,h,op,iris,look,far):
    """lidded, realistic eye; x,y in head units"""
    if op<.12:
        g.line([m(x-w,y+.03),m(x,y+h*.6),m(x+w,y+.02)],INK,max(2,.05*k),True)
        g.line([m(x-w*.7,y-h*.7),m(x+w*.6,y-h*.75)],SD,max(1,.025*k));return
    o=h*op;up=[(x-w,y+h*.25),(x-w*.45,y-o*.8),(x+w*.25,y-o),(x+w*.8,y-o*.35),(x+w*1.05,y+h*.1)];lo=[(x+w*.45,y+h*.62),(x-w*.35,y+h*.68)]
    P=[m(*q) for q in up+lo];g.path(P);g.c.save();g.c.clip();g.bg(WH)
    r=w*.56*iris;ix=x+look*w*.42;iy=y-h*.12
    g.poly([m(*q) for q in E(ix,iy,r,r)],SD,INK,max(1,.022*k));g.poly([m(*q) for q in E(ix,iy,r*.52,r*.52)],INK,None)
    if k>60:
        for i in range(10):a=i*2*pi/10;g.line([m(ix+r*.6*cos(a),iy+r*.6*sin(a)),m(ix+r*.88*cos(a),iy+r*.88*sin(a))],SK,1)
    g.poly([m(x-w,y-o-.1),m(x+w,y-o-.1),m(x+w,y-o*.55),m(x-w,y-o*.35)],INK if k<60 else SD,None)      # lid shadow
    g.poly([m(*q) for q in E(ix+r*.35,iy-r*.3,r*.24,r*.24,8)],WH,None);g.c.restore()
    g.line([m(*q) for q in up],INK,max(2,.052*k),True);g.line([m(x+w*1.0,y+h*.1),m(x+w*1.28,y-h*.18)],INK,max(1,.035*k))
    g.line([m(x+w*.8,y+h*.42),m(x+w*.35,y+h*.66),m(x-w*.45,y+h*.7)],INK if k>60 else SD,max(1,.018*k),True)
    g.line([m(x-w*.8,y-o*.85-.02),m(x,y-o-.075),m(x+w*.95,y-o*.5-.04)],INK if k>60 else SD,max(1,.02*k),True)  # crease
    g.line([m(x-w*.5,y+h*1.25),m(x+w*.4,y+h*1.3)],SD,max(1,.02*k))                                             # tired
def head(g,x,y,k,t,ex='calm',look=0,flip=1,tilt=0,who='tavi',shade=True,wind=0,blink=False):
    op,ir,bi,bo,mo=EXP[ex]
    if blink:op=0
    ct,s_=cos(tilt),sin(tilt)
    def m(a,b): a*=flip;return (x+k*(a*ct-b*s_),y+k*(a*s_+b*ct))
    M=lambda L:[m(*q) for q in L]
    old=who=='bram'
    g.poly(M([(-.6,.35),(.1,.85),(.12,1.35),(.35,2.3),(-1.0,2.3),(-.68,1.2)]),SK)                              # neck
    g.poly(M([(-.6,.35),(.1,.85),(.13,1.25),(-.14,1.4),(-.45,2.3),(-1.0,2.3),(-.68,1.2)]),INK if k<60 else SD,None)
    F=[(-.72,-.55),(-.7,.05),(-.6,.42),(-.3,.8),(.1,1.04),(.34,1.03),(.49,.82),(.59,.48),(.72,.14),(.67,-.12),(.75,-.36),(.7,-.7),(.4,-1.0),(-.3,-1.02)]
    if old:F=[(-.74,-.55),(-.72,.05),(-.62,.5),(-.34,.95),(.06,1.16),(.38,1.12),(.5,.86),(.52,.5),(.71,.16),(.66,-.12),(.77,-.36),(.7,-.7),(.4,-1.0),(-.3,-1.02)]
    Q=M(F)
    def loc(p,w=.13):                                                                                          # one lock of hair
        L=M(p);g.line(L,INK,max(3,(w+.07)*k),True);g.line(L,HR,max(2,w*k),True);n=len(L)
        for i in range(n-1):
            (x0,y0),(x1,y1)=L[i],L[i+1];g.line([(x0+(x1-x0)*.35,y0+(y1-y0)*.35),(x0+(x1-x0)*.55,y0+(y1-y0)*.55)],HL,max(1,.035*k))
    if not old:
        w=(.03+wind*.05)*sin(t*pi/4);w2=(.03+wind*.05)*sin(t*pi/4+1)
        for i in range(5):loc([(-.5-.05*i,-1.0+.1*i),(-.98-.04*i,-.55+.12*i),(-1.02-.03*i+w,.05+.12*i),(-.86-.07*i+w2*1.6,.52+.1*i)],.17)
    g.blob(Q,SK,None);g.path(Q);g.c.save();g.c.clip()
    if shade:                                                                                                  # single hard light from the front
        g.poly(M([(-1,-1.3),(-.3,-1.1),(-.36,-.5),(-.5,-.28),(-.42,-.05),(-.5,.12),(-.2,.3),(-.3,.52),(-.12,.8),(.12,1.0),(.3,1.3),(-1,1.3)]),SD,None)
        g.poly(M([(.0,-.34),(.3,-.26),(.27,.0),(.38,.3),(.3,.36),(.17,.3),(.2,.05),(.08,-.16)]),SD,None)       # nose side
        g.poly(M([(.4,-.3),(.72,-.32),(.66,-.12),(.42,-.17)]),SD,None);g.poly(M([(-.4,-.32),(.1,-.27),(.06,-.17),(-.36,-.18)]),SD,None)
        g.line(M([(.71,.1),(.62,.48),(.52,.88)]),RIM,max(2,.07*k),True)
    if old:
        for q in([(-.05,-.72),(.35,-.76),(.66,-.7)],[(-.1,-.57),(.3,-.6),(.68,-.54)],[(-.5,.02),(-.64,-.04)],[(-.48,.08),(-.62,.12)],[(-.02,.28),(-.12,.5)],[(-.3,.14),(-.05,.17)],[(.44,.13),(.6,.11)]):g.line(M(q),INK if k>34 else SD,1,True)
    g.c.restore();g.blob(Q,None,INK,2)
    # ear
    g.blob(M([(-.7,-.16),(-.84,-.24),(-.93,-.08),(-.86,.16),(-.74,.26),(-.66,.1)]),SD);g.line(M([(-.76,-.1),(-.84,-.06),(-.79,.1)]),INK,1)
    if not old:g.poly(M(E(-.79,.31,.035,.035,8)),LT,None)
    if not old:
        g.blob(M([(.7,-.6),(.76,-.86),(.6,-1.16),(.2,-1.36),(-.35,-1.36),(-.82,-1.12),(-1.02,-.68),(-.92,-.3),(-.74,-.22),(-.66,-.5),(-.38,-.74),(.1,-.78),(.45,-.72)]),HR)
        for i in range(6):q=-.8+i*.26;g.line(M([(q,-.72-.09*min(i,2)),(q+.1,-1.02-.05*min(i,3)),(q+.32,-1.2+.03*i)]),HL,max(1,.03*k),True)
        loc([(.35,-1.2),(.62,-.86),(.74+w*.5,-.5),(.72+w,-.2)],.1);loc([(-.5,-1.05),(-.74,-.5),(-.72+w*.6,.05),(-.63+w2,.48)],.13)
    eye(g,m,k,-.14,-.08,.25,.125 if not old else .1,op,ir,look*flip,False)
    eye(g,m,k,.5,-.08,.165,.12 if not old else .095,op if ex!='wince' else .5,ir,look*flip,True)
    bc=GY if old else INK
    g.poly(M([(.12,-.22+bi),(-.1,-.33+(bi+bo)/2),(-.45,-.27+bo),(-.12,-.25+(bi+bo)/2),(.12,-.15+bi)]),bc,bc if old else INK,1)
    g.poly(M([(.38,-.22+bi),(.52,-.32+(bi+bo)/2),(.72,-.27+bo),(.54,-.25+(bi+bo)/2),(.39,-.15+bi)]),bc,bc if old else INK,1)
    n=[(.36,-.12),(.41,.05),(.5,.25),(.46,.34),(.36,.36)] if not old else [(.38,-.14),(.5,.04),(.55,.26),(.48,.37),(.36,.38)]
    g.line(M(n),INK,max(1,.03*k),True);g.line(M([(.22,.3),(.19,.36),(.26,.38)]),INK,max(1,.03*k),True)
    if old:                                                                                                    # cropped grey beard
        B=[(-.7,.1),(-.6,.18),(-.3,.42),(-.02,.5),(.2,.46),(.36,.43),(.52,.47),(.62,.4),(.6,.75),(.55,1.12),(.36,1.38),(.05,1.42),(-.34,1.16),(-.64,.7)]
        g.blob(M(B),GY);g.path(M(B));g.c.save();g.c.clip();g.poly(M([(-.8,0),(-.3,.4),(-.1,.8),(.1,1.1),(.2,1.5),(-.9,1.5)]),ST,None)
        for i in range(9):g.line(M([(-.45+i*.12,.62+(i%3)*.1),(-.38+i*.11,.86+(i%3)*.12)]),INK if i<4 else ST,1)
        g.c.restore()
    o={'talk':[.02,.075,.035,.1,.02,.06][t//2%6]}.get(mo,0)
    Y=.64
    if mo=='talk' and o>.03 or mo=='gasp':
        o=max(o,.12 if mo=='gasp' else 0);g.blob(M([(.07,Y),(.27,Y-.05),(.36,Y-.04),(.5,Y),(.37,Y+o),(.24,Y+o)]),INK,SD,max(1,.03*k))
        g.line(M([(.17,Y-.01),(.42,Y-.01)]),WH,max(1,.03*k))
    elif mo=='grit':
        g.poly(M([(.04,Y-.03),(.5,Y-.05),(.47,Y+.07),(.08,Y+.09)]),WH,INK,max(1,.035*k));g.line(M([(.06,Y+.03),(.48,Y+.01)]),INK,1)
    else:
        e=-.05 if mo=='wry' else .01
        g.line(M([(.05,Y+.015),(.2,Y-.01),(.34,Y+.015),(.5,Y+e)]),INK,max(1,.035*k),True)
        if mo=='wry':g.line(M([(.55,Y-.12),(.57,Y+.0)]),INK,1)
    if not old:
        if mo in('shut','wry','talk') and o<.05:g.poly(M([(.08,Y+.01),(.21,Y-.06),(.29,Y-.035),(.37,Y-.06),(.49,Y+.005)]),SD,None);g.blob(M([(.12,Y+.035),(.3,Y+.05),(.46,Y+.03),(.37,Y+.115),(.2,Y+.12)]),SD,None);g.line(M([(.27,Y+.075),(.37,Y+.07)]),SK if k<60 else RIM,max(1,.025*k));g.line(M([(.06,Y+.015),(.2,Y),(.34,Y+.02),(.5,Y+(-.05 if mo=='wry' else .01))]),INK,max(1,.03*k),True)
        g.line(M([(.2,Y+.19+o*.8),(.38,Y+.185+o*.8)]),SD,1)
        g.line(M([(-.33,.2),(-.18,.36)]),RIM,max(1,.03*k));g.line(M([(-.31,.3),(-.22,.26)]),RIM,1)             # old scar
    else:g.blob(M([(-.0,.52),(.2,.46),(.38,.44),(.56,.5),(.5,.6),(.34,.55),(.16,.58),(.0,.64)]),GY,INK,1)
    return m,M
def goggles(g,M,k,dy=0):
    g.poly(M([(-1.16,-.72+dy),(-.35,-.84+dy),(-.35,-.72+dy),(-1.14,-.58+dy)]),INK)
    for cx,rx in((-.12,.3),(.5,.2)):
        g.poly(M(E(cx,-.72+dy,rx+.05,.2)),ST);g.poly(M(E(cx,-.72+dy,rx-.05,.12)),JD);g.poly(M([(cx-.12,-.68+dy),(cx+.02,-.82+dy),(cx+.1,-.82+dy),(cx-.02,-.64+dy)]),LT,None)
def coat(g,x,y,k,flip=1):
    m=lambda a,b:(x+a*k*flip,y+b*k);M=lambda L:[m(*q) for q in L]
    g.poly(M([(-2.3,3),(-2.1,1.75),(-1.0,1.25),(-.2,1.7),(.35,1.45),(1.15,1.75),(1.5,3)]),JK);g.poly(M([(-2.3,3),(-2.1,1.75),(-1.0,1.25),(-.55,1.75),(-.75,3)]),JD,None)
    g.poly(M([(-1.12,1.3),(-.85,.72),(-.3,1.3),(-.05,1.95),(-.5,2.1)]),JD);g.poly(M([(.62,1.5),(.38,1.02),(.2,1.45),(-.05,1.95),(.35,2.0)]),JK)
    g.line(M([(-.05,1.95),(-.1,3)]),INK,2);g.line(M([(.75,1.9),(.95,2.6)]),INK,1);g.line(M([(-1.6,1.7),(-1.5,2.4)]),INK,1)
def tavi(g,x,y,k,t,ex='calm',look=0,flip=1,tilt=0,wind=0,body=True,gog=True,blink=False):
    if body:coat(g,x,y,k,flip)
    m,M=head(g,x,y,k,t,ex,look,flip,tilt,'tavi',True,wind,blink)
    if gog:goggles(g,M,k)
    return m,M
def cabin(g,t,lx=0):
    """night cab: window band with passing lights, frame in black"""
    g.bg(B1);g.poly([(0,14),(256,6),(256,52),(0,56)],B2,None);x=(t*8)%64
    for o in range(-64,330,64):
        g.poly([(o-x,56),(o-x+10,38),(o-x+26,41),(o-x+40,32),(o-x+52,43),(o-x+66,56)],B1,None);g.poly([(o-x+30,20),(o-x+58,19),(o-x+58,21),(o-x+30,22)],B3,None)
    g.poly([(0,0),(256,0),(256,8),(0,15)],INK,None);g.poly([(0,56),(256,51),(256,88),(0,88)],INK,None)
    g.poly([(24+lx,0),(44+lx,0),(26+lx,88),(0+lx,88)],INK,None)
    g.line([(0,60),(256,55)],ST,1)
def dark(g,t,n=9,seed=3):                       # roadside lamps smearing past
    g.bg(INK);R=random.Random(seed)
    for i in range(n):
        y=6+R.random()*76;x=(R.random()*320-(t%4)*70)%340-60;L=30+R.random()*60;h=R.choice([1,1,2,3])
        g.poly([(x,y),(x+L,y),(x+L,y+h),(x,y+h)],[B2,B1,B3][i%3],None)

# ---------- shots: f(g,t,n,ch) ----------
def s_talk(g,t,n,ch,ex='talk'):
    cabin(g,t);tavi(g,150,34,31,t,ex,look=.35,blink=t==4);g.poly([(188,88),(204,70),(256,62),(256,88)],INK,None);g.line([(190,86),(205,70),(256,62)],ST,1)
def s_calm(g,t,n,ch):
    cabin(g,t,190);tavi(g,96,34,31,t,'calm',look=-.45,flip=-1,blink=t==10)
def s_grin(g,t,n,ch):
    cabin(g,t,-30);tavi(g,120,36,35,t,'wry',look=.5 if t<8 else -.1,tilt=-.05)
def s_fierce(g,t,n,ch):
    dark(g,t,12,2);q=min(t,8)*.7;tavi(g,118,38,41+q,t,'hard',look=.4,tilt=.07)
def s_look(g,t,n,ch,ex='hard'):
    q=min(t,8)*.8;tavi(g,104,44,92+q,t,ex,look=.45,body=False,gog=False)
    if t>=4:                                      # reflected road light slides over her face
        x=(t%8)*34-20;g.c.save();g.c.set_operator(cairo.OPERATOR_OVER);g.poly([(x,0),(x+5,0),(x-15,88),(x-20,88)],RIM,None);g.c.restore()
    g.poly([(0,0),(256,0),(256,5),(0,5)],INK,None);g.poly([(0,83),(256,83),(256,88),(0,88)],INK,None)
def s_shock(g,t,n,ch):
    g.bg(INK if t<2 else B1);j=[0,2,-2,1][t//1%4];tavi(g,108+j,44,58+t,t,'shock',look=.3,body=True,gog=False)
def s_dizzy(g,t,n,ch):
    """after the crash: she lifts her head off the wheel behind cracked glass"""
    g.bg(B1);g.poly([(0,0),(256,0),(256,30),(0,44)],B2,None);a=.42-.3*min(1,t/9);tavi(g,120,44+8*(1-min(1,t/9)),33,t,'wince',tilt=a)
    g.poly([(0,78),(256,70),(256,88),(0,88)],INK,None);rim(g,186,100,62,36,.5,7)
    c=(206,22)
    for i,(x,y) in enumerate([(256,4),(256,52),(196,88),(150,60),(128,0),(176,0),(232,0),(230,88)]):
        mx,my=(c[0]+x)/2+(i%3-1)*4,(c[1]+y)/2+(i%2)*5;g.line([c,(mx,my),(x,y)],WH if i%2 else GY,1)
    for r in(9,20):g.poly([(c[0]+r*cos(i*.8)*(1+.15*(i%2)),c[1]+r*.8*sin(i*.8)) for i in range(8)],None,GY,1)
    for i in range(3):g.ell(60+i*14+(t%8),20-i*6-(t%8)*.5,10+i*3,6+i,B3 if i%2 else B2,None)
def limb(g,p0,w0,p1,w1,cols,o=INK):
    """tapered forearm from p0 to p1, light on the upper edge"""
    dx,dy=p1[0]-p0[0],p1[1]-p0[1];L=math.hypot(dx,dy) or 1;nx,ny=-dy/L,dx/L
    if ny>0:nx,ny=-nx,-ny                                      # normal points up, toward the windshield
    q=lambda u,v:(p0[0]+dx*u+nx*v*(w0+(w1-w0)*u),p0[1]+dy*u+ny*v*(w0+(w1-w0)*u))
    g.poly([q(0,1),q(1,1),q(1,-1),q(0,-1)],cols[0],o,2);g.poly([q(0,.92),q(1,.92),q(1,.25),q(.6,.05),q(.3,.38),q(0,.2)],cols[1],None)
    for u in(.14,.3,.5,.72):g.line([q(u,.9),q(u+.05,.2),q(u+.02,-.5)],INK,1,True)
    g.line([q(.02,.86),q(1,.86)],cols[2],1)
    return q
def hand(g,x,y,k,rot=0,fl=1,sl=True,elbow=None,C=(SK,SD,RIM,INK,ST,GY,JK)):
    """right hand (fl=1; -1 mirrors to a left) closed round a rim, seen from the driver's side:
    light comes from the windshield, so the curled fingers are lit and the back of the hand falls dark.
    Local frame: -x thumb side, +y toward the wrist; the rim runs along y = -.1"""
    sk,sd,ri,k0,gm,gh,jk=C;c,s_=cos(rot),sin(rot);big=k>15
    m=lambda a,b:(x+k*(a*fl*c-b*s_),y+k*(a*fl*s_+b*c));M=lambda L:[m(*q) for q in L]
    if sl:
        w=m(.1,1.1);e=elbow or m(.3,4.6);dx,dy=e[0]-w[0],e[1]-w[1];L=math.hypot(dx,dy) or 1;ux,uy=dx/L,dy/L;nx,ny=-uy,ux
        q=lambda u,v:(w[0]+ux*u*k+nx*v*k,w[1]+uy*u*k+ny*v*k);lit=-1 if nx*1+ny*-.3>0 else 1
        g.poly([q(-.25,-.44),q(-.25,.44),q(.35,.46),q(.35,-.46)],sd,INK,2)                                # wrist
        g.poly([q(.3,-.62),q(.3,.62),q(5,1.15),q(5,-1.15)],jk,INK,2)                                      # jacket sleeve
        g.poly([q(.3,.62*-lit),q(.3,.1*-lit),q(1.2,.3*-lit),q(1.7,-.05*-lit),q(2.6,.35*-lit),q(5,.2*-lit),q(5,1.15*-lit)],INK,None)
        g.poly([q(.18,-.6),q(.18,.6),q(.5,.65),q(.5,-.65)],INK,gm,1)                                       # cuff
        for u in(1.3,2.2):g.line([q(u,.75*lit),q(u+.25,.2*lit)],INK,1)
    S=[(-.74,-.18),(-.7,-.5),(-.5,-.66),(-.3,-.64),(-.12,-.72),(.08,-.7),(.27,-.71),(.44,-.63),(.62,-.55),(.72,-.32),(.76,.08),(.62,.62),(.5,1.02),(-.34,1.02),(-.52,.7),(-.72,.25)]
    P=M(S);g.blob(P,sk,None);g.path(P);g.c.save();g.c.clip()
    g.poly(M([(-.3,-.06),(-.22,.04),(-.06,-.08),(.06,.06),(.24,-.08),(.36,.05),(.5,-.06),(.9,-.1),(.9,1.2),(-.2,1.2),(-.02,.7),(.12,.3),(-.12,.2)]),sd,None)   # back of hand in shade, below the knuckles
    g.poly(M([(-.9,.45),(-.5,.62),(-.36,1.2),(-.9,1.2)]),sd,None)
    g.poly(M([(.56,-.7),(.8,-.6),(.85,.1),(.62,.0)]),sd,None)
    if big:
        for u,v in((-.3,-.16),(.3,.2)):g.line(M([(u,.2),(v,.68)]),sd if u<0 else sk,1)                                   # tendons
    g.c.restore();g.blob(P,None,INK,2 if big else 1)
    for u,v,w in((-.34,-.62,-.05),(-.02,-.69,-.02),(.3,-.67,-.02)):g.line(M([(u,v),(u+.015,w-.12)]),INK if big else sd,2 if k>24 else 1)   # fingers held together
    if big:
        for u in(-.52,-.19,.13,.44):g.line(M([(u-.07,-.2),(u+.06,-.23)]),ri,1);g.line(M([(u-.1,-.46),(u+.1,-.49)]),sd,1)
    T=[(-.6,.5),(-.8,.24),(-.98,.04),(-1.14,-.14),(-1.17,-.34),(-1.04,-.45),(-.86,-.38),(-.66,-.2),(-.48,.02),(-.44,.34)]    # thumb along the near face
    TP=M(T);g.blob(TP,sk,None);g.path(TP);g.c.save();g.c.clip();g.poly(M([(-1.3,-.2),(-1.06,-.12),(-.84,.08),(-.62,.34),(-.5,.6),(-1.4,.6)]),sd,None);g.c.restore()
    g.line(TP[:9],INK,2 if big else 1,True)
    if big:g.line(M([(-1.1,-.35),(-1.0,-.38)]),ri,2 if k>24 else 1);g.line(M([(-.84,-.3),(-.92,-.14)]),sd,1)
def rim(g,cx,cy,rx,ry,a,w,tilt=0,C=(INK,ST,GY),spokes=True):
    """steering wheel in perspective; a = steering angle"""
    k,m_,h=C;ct,s_=cos(tilt),sin(tilt)
    W_=lambda q,r=1.:(cx+rx*r*cos(q)*ct-ry*r*sin(q)*s_,cy+rx*r*cos(q)*s_+ry*r*sin(q)*ct)
    arc=lambda q0,q1,r,n=30:[W_(q0+(q1-q0)*i/n,r) for i in range(n+1)]
    if spokes:
        for q in(pi/2,pi/2+1.95,pi/2-1.95):
            q+=a;d=.075
            P=[W_(q-d*3.2,.2),W_(q-d,.55),W_(q-d*1.3,.97),W_(q+d*1.3,.97),W_(q+d,.55),W_(q+d*3.2,.2)];g.poly(P,m_,k,2);g.line(P[:3],h,1)
            for r in(.42,.6,.78):g.poly([(W_(q,r)[0]+dx,W_(q,r)[1]+dy) for dx,dy in E(0,0,w*.2,w*.17,8)],k,None)
        g.poly(arc(0,2*pi,.25),k,m_,2);g.poly(arc(0,2*pi,.17),m_,k,1);g.line(arc(pi*1.05,pi*1.8,.21,10),h,1)
    g.line(arc(0,2*pi,1,60),k,w+4);g.line(arc(0,2*pi,1,60),m_,w);g.line([(x,y+w*.24) for x,y in arc(0,2*pi,1,60)],k,w*.62)
    g.line([(x,y-w*.3) for x,y in arc(pi*1.12,pi*1.42,1,14)],h,max(1,w*.13));g.line([(x,y-w*.3) for x,y in arc(pi*1.6,pi*1.86,1,14)],h,1)
    for i in range(22):
        q=a+i*2*pi/22;x,y=W_(q);g.line([(x-1,y-w*.36),(x+1,y+w*.05)],k,1)                                  # leather wrap, turns with the wheel
    return W_
def dial(g,x,y,rx,ry,v,C=(INK,ST,GY,LT,RD)):
    k,m_,h,l,r=C;g.ell(x,y,rx+2,ry+2,k,m_,2);g.ell(x,y-1,rx+2,ry+2,None,h,1,pi*1.15,pi*1.6)
    for i in range(9):
        q=pi*.8+i*pi*1.4/8;f=.68 if i%2 else .55;g.line([(x+rx*.88*cos(q),y+ry*.88*sin(q)),(x+rx*f*cos(q),y+ry*f*sin(q))],r if i>6 else l,1)
    q=pi*.8+v*pi*1.4;g.line([(x-rx*.15*cos(q),y-ry*.15*sin(q)),(x+rx*.78*cos(q),y+ry*.78*sin(q))],h,1);g.ell(x,y,1.5,1.5,m_,None)
def s_wheel(g,t,n,ch,d=-1):
    """tight on the wheel from just behind her shoulder, light coming through the glass"""
    p=min(1,t/4);p=p*p*(3-2*p);a=d*1.0*p
    g.bg(B1);g.poly([(0,0),(256,0),(256,20),(0,26)],B2,None);x=-d*t*16                                       # world slewing past the glass
    for o in range(-160,420,70):g.poly([(o+x,26),(o+x+16,12),(o+x+34,15),(o+x+52,6),(o+x+76,24)],B1,None)
    g.poly([(0,0),(256,0),(256,3),(0,5)],INK,None);g.poly([(222,0),(240,0),(256,24),(256,34)],INK,None)
    g.blob([(-20,110),(-20,30),(40,24),(74,16),(128,12),(182,15),(214,22),(276,28),(276,110)],INK,None)        # cowl
    g.line([(-20,30),(40,24),(74,16),(128,12),(182,15),(214,22),(276,28)],GY,1,True);g.line([(76,24),(128,19),(182,23)],ST,1,True)
    dial(g,98,42,19,16,.35+.3*p);dial(g,158,42,19,16,.75-.45*p);g.ell(128,34,5,4,INK,ST,1);g.line([(128,34),(131,32)],RD,1)
    for i in range(3):g.poly([(20+i*13,46-i),(29+i*13,45-i),(29+i*13,50-i),(20+i*13,51-i)],LT if i==1 else ST,INK,1)
    g.line([(206,44),(250,48)],ST,2);g.line([(206,52),(250,56)],ST,1)
    Wh=rim(g,128,92,96,60,a*.8,12)
    for s in(-1,1):
        q=-pi/2+s*.84+a*.5;hx,hy=Wh(q);el=(128+s*92+d*8*p,170)
        ang=math.atan2(el[1]-hy,el[0]-hx)-pi/2;hand(g,hx,hy+3,25,ang*.55+s*.3+a*.25,s,True,el)
        if s<0:                                                                                              # her father's watch
            wx,wy=hx+(el[0]-hx)*.235,hy+(el[1]-hy)*.235;g.ell(wx,wy,6,5,ST,INK,1);g.ell(wx,wy,4,3,WH,None);g.line([(wx,wy),(wx+2,wy-2)],INK,1)
def s_wheelL(g,t,n,ch):s_wheel(g,t,n,ch,-1)
def s_wheelR(g,t,n,ch):s_wheel(g,t,n,ch,1)
def s_brake(g,t,n,ch):
    """down in the footwell: the sole of a work boot drives the pedal into the floor"""
    p=min(1,t/2.);y=17*p
    g.bg(INK);g.poly([(168,0),(256,0),(256,70),(214,88),(150,88)],B1,None);g.poly([(206,0),(238,0),(206,88),(176,88)],B2,None)
    g.poly([(0,72),(256,62),(256,88),(0,88)],INK,ST,1)                                             # ribbed floor mat
    for i in range(12):g.line([(6+i*23,72-i*.9),(-16+i*25,88)],ST,1)
    for w,c in((13,INK),(9,ST),(3,GY)):g.line([(228,-4),(204,26),(196,40+y)],c,w)                    # pedal arm, foreshortened
    c=g.c;c.save();c.translate(186,46+y);c.rotate(-.2-.1*p)
    g.poly([(-34,-13),(26,-17),(32,15),(-30,20)],INK,GY,1);g.poly([(-31,-10),(24,-14),(29,12),(-27,17)],ST,None)
    for i in range(6):g.poly([(-28+i*9.4,-10-i*.6),(-23+i*9.4,-10-i*.6),(-20+i*9.4,14-i*.6),(-25+i*9.4,15-i*.6)],INK,None)
    c.restore()
    c.save();c.translate(118,24+y*.95);c.rotate(-.1-.12*p)
    g.poly([(-74,-90),(-14,-90),(-6,-14),(-62,-4)],JD,INK,2);g.poly([(-40,-90),(-14,-90),(-6,-14),(-30,-10)],JK,None)     # trouser leg
    for i,(u,v) in enumerate(((-30,-52),(-36,-36),(-26,-26))):g.line([(u-16,v+4),(u+4,v),(u+14,v+6)],INK,2,True)
    g.poly([(-66,-16),(-4,-22),(0,-8),(-64,-1)],INK,ST,1)                                            # cuff
    U=[(-64,-4),(-34,-12),(-2,-14),(12,-4),(30,2),(56,4),(74,12),(80,24),(74,33),(20,34),(-30,35),(-62,33),(-70,16)]
    g.blob(U,INK,ST,1);g.path(U);c.save();c.clip()
    g.blob([(-2,-12),(14,0),(34,6),(58,8),(74,16),(60,18),(36,15),(12,10),(-6,2)],HL,None);g.blob([(38,7),(56,8),(70,14),(56,14)],GY,None)      # polished toe
    g.poly([(-70,-8),(-44,-8),(-50,40),(-74,40)],HL,None);g.line([(-34,-8),(-26,12),(-30,34)],ST,1,True);g.line([(8,2),(2,16),(10,33)],ST,1,True);g.line([(20,6),(17,14)],ST,1)
    c.restore()
    for i in range(5):g.line([(-14+i*7,-10+i*3.2),(-4+i*7,-15+i*3.6)],GY,2);g.line([(-14+i*7,-10+i*3.2),(-3+i*7.4,-9+i*3.6)],ST,1)
    g.poly([(-68,32),(20,33),(76,32),(82,26),(80,40),(18,41),(8,46),(-10,46),(-14,41),(-24,47),(-68,47)],INK,ST,1)
    for i in range(10):g.line([(-64+i*14.6,42),(-60+i*14.6,38)],ST,2)
    c.restore()
def s_boost(g,t,n,ch):
    """hand on a worn shifter; thumb takes the guarded switch"""
    p=min(1,t/3.);dark(g,t,7,11);g.poly([(150,0),(256,0),(256,40),(170,22)],B1,None)
    g.blob([(-20,110),(-10,52),(50,40),(130,38),(210,44),(270,58),(276,110)],INK,GY,1)                # console
    g.poly([(150,50),(226,55),(230,84),(146,80)],INK,ST,1)
    for i in range(3):
        x=166+i*22;g.poly([(x-7,58+i),(x+7,59+i),(x+7,76+i),(x-7,75+i)],ST,INK,1);on=i==0 and t>=3;g.line([(x,68+i),(x-1,60+i if on or i else 76)],WH if on else GY,3);g.ell(x,80+i,2,2,RD if on else JD,ST,1)
    dial(g,40,70,18,15,.3+.62*p)
    g.blob([(76,88),(84,72),(112,66),(140,72),(150,88)],JD,ST,1)                                      # leather boot of the lever
    for i in range(5):g.line([(86+i*14,88),(97+i*7,70)],ST,1)
    x=106+p*15;yy=27-p*5
    g.line([(113,72),(x,yy+8)],INK,10);g.line([(113,72),(x,yy+8)],ST,6);g.line([(111,70),(x-2,yy+8)],GY,1)
    g.ell(x,yy,13,12,INK,GY,1);g.ell(x-3,yy-4,4,3,GY,None)
    hand(g,x-1,yy+7,24,-.12+p*.1,-1,True,(x+66,140))
def coupe(g,x,y,k,rot=0,susp=0.,crush=0.,t=0,brake=False,lamp=True,beam=False,P=(0,10,11,12,13,14,15,9)):
    """the old car, side on, nose to the right. scene palette. k = pixels per metre, y = ground line"""
    K_,bd,dk,gl,lt,hi,md,wh=P;c_,s_=cos(rot),sin(rot)
    def m(a,b):
        if crush and a>1.0:a=1.0+(a-1.0)*(1-.55*crush);b=b+crush*.22*max(0,1-abs(a-1.35)*2.2)*(b>.8)
        return (x+k*(a*c_+b*s_),y+k*(a*s_-b*c_))
    M=lambda L:[m(*q) for q in L];lw=2 if k>14 else 1
    g.poly(M([(-2.1,.45),(2.2,.42),(2.1,.25),(-2.0,.25)]),K_,None)
    body=[(-2.28,.5),(-2.26,.92),(-2.12,1.08),(-1.72,1.12),(-1.02,1.6),(-.1,1.64),(.3,1.56),(.82,1.1),(1.9,1.0),(2.24,.88),(2.3,.5),(1.95,.36),(-2.0,.36)]
    g.poly(M(body),bd,K_,lw)
    g.poly(M([(-2.24,.76),(2.26,.7),(2.28,.5),(1.95,.38),(-2.0,.38),(-2.26,.5)]),dk,None)                 # lower half in shade
    g.poly(M([(-2.05,1.04),(-1.7,1.07),(.8,1.05),(1.9,.96),(2.18,.86),(.8,.96),(-2.1,.96)]),wh if k>20 else hi,None)   # light along the shoulder
    g.poly(M([(-1.58,1.13),(-1.0,1.53),(-.66,1.55),(-.66,1.12)]),gl,K_,1);g.poly(M([(-.56,1.12),(-.56,1.55),(-.12,1.57),(.22,1.5),(.62,1.12)]),gl,K_,1)
    g.poly(M([(-.4,1.12),(-.12,1.56),(.04,1.54),(-.2,1.12)]),hi,None);g.poly(M([(.3,1.12),(.33,1.42),(.18,1.47),(.05,1.4),(.02,1.12)]),K_,None)   # driver
    g.line(M([(-.62,1.1),(-.64,.44)]),K_,1);g.line(M([(.62,1.06),(.6,.44)]),K_,1);g.line(M([(-.5,.9),(-.3,.9)]),K_,1);g.line(M([(-2.2,.72),(2.2,.66)]),K_,1)
    g.poly(M([(2.14,.88),(2.27,.84),(2.29,.68),(2.15,.68)]),lt if lamp else md,K_,1);g.poly(M([(-2.29,.92),(-2.18,.94),(-2.18,.72),(-2.29,.72)]),lt if brake else dk,K_,1)
    g.poly(M([(2.18,.56),(2.4,.55),(2.4,.42),(2.16,.4)]),hi,K_,1);g.poly(M([(-2.4,.56),(-2.18,.58),(-2.18,.42),(-2.4,.42)]),hi,K_,1)
    g.poly(M([(-1.15,1.66),(.05,1.68),(.05,1.76),(-1.15,1.74)]),K_,None);g.poly(M([(-.98,1.76),(-.12,1.78),(-.12,2.42),(-.98,2.4)]),hi,K_,lw);g.poly(M([(-.98,1.76),(-.5,1.77),(-.5,2.41),(-.98,2.4)]),md,None)
    g.line(M([(-.8,1.74),(-.8,2.42)]),K_,1);g.line(M([(-.3,1.76),(-.3,2.42)]),K_,1);q=m(-.08,2.1);g.ell(q[0],q[1],k*.1+1,k*.27,lt,K_,1,rot=rot)
    for wx in(-1.38,1.42):
        q=m(wx,.44);g.ell(q[0],q[1],k*.53,k*.5,K_,None)
        if wx>0 and crush:wx-=.3*crush
        q=m(wx,.42-susp*.24);g.ell(q[0],q[1],k*.42,k*.42,K_,md,1);g.ell(q[0],q[1],k*.24,k*.24,hi,K_,1)
        for i in range(4):a=t*1.3+i*pi/2;g.line([(q[0]+k*.06*cos(a),q[1]+k*.06*sin(a)),(q[0]+k*.21*cos(a),q[1]+k*.21*sin(a))],K_,1)
    if beam:
        q=m(2.3,.78);g.poly([q,(q[0]+k*9,q[1]-k*.9),(q[0]+k*9,q[1]+k*.8)],lt,None)
    return m
def place(g,sc,t,hor,mv=1.):
    """background for the drawn action shots, in each chapter's own palette"""
    g.bg(1);g.poly([(0,hor-26),(256,hor-32),(256,90),(0,90)],2,None);g.poly([(0,hor-9),(256,hor-13),(256,90),(0,90)],3,None)
    x=-t*7*mv
    if sc==1:
        for o in range(-80,420,80):g.poly([(o+x*.4,hor),(o+x*.4+12,hor-13),(o+x*.4+48,hor-13),(o+x*.4+64,hor)],4,None)
    elif sc==5:
        g.bg(0)
        for o in range(-80,520,64):q=o-(t*16*(mv>0))%64;g.poly([(q,0),(q+9,0),(q+9,90),(q,90)],14,None);g.poly([(q+22,14),(q+50,14),(q+50,18),(q+22,18)],13,None)
        g.poly([(0,hor),(256,hor),(256,90),(0,90)],15,None);return
    elif sc==3:
        for i,o in enumerate(range(-90,480,46)):h=[18,9,26,14,22][i%5];g.poly([(o+x*.5,hor),(o+x*.5,hor-h),(o+x*.5+40,hor-h),(o+x*.5+40,hor)],[11,14,12,15,10][i%5],0,1)
    elif sc==6:
        for o in range(-88,440,88):q=o-(t*8*(mv>0))%88;g.poly([(q,0),(q+6,0),(q+6,90),(q,90)],15,None);g.poly([(q+6,8),(q+22,8),(q+6,24)],15,None);g.poly([(q,8),(q-16,8),(q,24)],15,None);g.poly([(q+1,8),(q+2,8),(q+2,90),(q+1,90)],14,None)
        g.poly([(0,2),(256,2),(256,8),(0,8)],15,None);return
    if sc in(2,4,7):
        g.poly([(0,hor),(256,hor),(256,90),(0,90)],5,None)
        for i in range(6):q=(i*61+x*.6)%300-30;g.line([(q,hor+5+i*4),(q+26,hor+5+i*4)],6,1)
    if sc==7:                                                              # its back, under us
        g.poly([(30,92),(58,46),(110,30),(170,34),(214,54),(236,92)],15,0,2);g.poly([(110,30),(170,34),(150,92),(120,92)],14,None);g.ell(140,58,20,15,0,14,1);g.ell(140,58,13,10,11,None);g.ell(140,58,5,4,13,None)
def s_jump(g,t,n,ch):
    """she leaves the ground: camera down in the gap, looking up"""
    u=min(1,t/(n-1.));hor=78 if ch!=5 else 80;place(g,ch,t,hor,1.2)
    if ch!=7:                                                             # broken lip, near side, sliding away
        q=-t*9;g.poly([(-20+q,60),(74+q,58),(84+q,64),(76+q,70),(86+q,78),(70+q,92),(-20+q,92)],7,0,2);g.line([(-20+q,61),(74+q,59)],9,2)
        for i in range(3):g.line([(76+q,66+i*7),(90+q,64+i*8)],14,1)
    x=34+u*150;y=68-(30 if ch!=7 else 38)*sin(min(1,.12+u*.88)*pi*.62)+2;rot=-.34+u*.5
    coupe(g,x,y,18 if ch!=7 else 14,rot,1.,0,t)
    R=random.Random(4)
    for i in range(12):                                                    # grit falling away beneath
        a=R.random();v=t-i*.3
        if v>0:px=30+a*70+v*(3+R.random()*5);py=60-R.random()*8-v*2.2+v*v*.42;g.poly([(px,py),(px+3,py-1),(px+2,py+3)],[15,14,9][i%3],None)
    if t<4:
        for d in(0,1):g.poly([(x-50-t*5,y-2+d*5),(x-46,y-8+d*4),(x-44,y+d*4)],13,None)
def s_land(g,t,n,ch):
    """landing: front wheels first, everything compresses"""
    place(g,ch,t+16,60,1.2);g.poly([(0,66),(256,64),(256,90),(0,90)],7,None);g.line([(0,66),(256,64)],9,2)
    for i in range(6):q=(i*58-t*26)%340-50;g.poly([(q,74),(q+30,74),(q+26,77),(q-4,77)],8,None)
    h=[16,7,0,0,3,4,2,0,0,0,0][min(t,10)];r=[.16,.11,.05,-.03,-.05,-.02,.02,.01,0,0,0][min(t,10)];su=[1,.8,-.9,-1.1,-.3,.3,-.2,-.3,0,0,0][min(t,10)];x=86+t*7
    coupe(g,x,80-h+max(0,-su)*3,27,r,su,0,t)
    R=random.Random(9)
    if t>=2:
        for i in range(16):
            v=t-1-R.random()*1.5
            if v>0 and v<7:a=R.random()*pi*.9+.15;px=x+30-cos(a)*v*13-v*8;py=80-sin(a)*v*8+v*v*1.1;g.line([(px,py),(px+4,py-2)],[13,9,13,10][i%4],1 if v>3 else 2)
        for i in range(6):
            v=t-2
            if v<9:g.ell(x-36-i*13-v*4,79-(i%3)*3,(6+v*1.2+(i%3)*2),(4+v*.6),14 if i%2 else 15,None)
def s_hit(g,t,n,ch):
    """impact, drawn on ones: nose folds, glass goes, then nothing but smoke"""
    place(g,ch,0,58,0);g.poly([(0,64),(256,62),(256,90),(0,90)],7,None);g.line([(0,64),(256,62)],9,1)
    j=[0,5,-4,3,-2,1][t] if t<6 else 0;x=104+j-(min(t,7)*2.6 if t>1 else -8+t*8);cr=min(1,max(0,t-0)/2.5)
    g.poly([(172+j,92),(164+j,66),(172+j,34),(196+j,16),(230+j,8),(262,14),(262,92)],0,None);g.poly([(172+j,34),(196+j,16),(230+j,8),(214+j,30),(190+j,44),(180+j,70),(164+j,66)],14,None);g.poly([(190+j,44),(214+j,30),(222+j,60),(196+j,92),(180+j,70)],15,None)
    rot=-.0+.12*sin(min(t,6)/6*pi);m=coupe(g,x,79-6*sin(min(t,6)/6*pi),30,rot,-.4 if t<5 else 0,cr,0,False,t<2)
    if t<3:                                                                # contact flare, small
        q=(166+j,58);
        for i in range(9):a=i*.7+t;r=(12 if i%2 else 24)*(1-.25*t);g.poly([(q[0]+3*cos(a+1.5),q[1]+3*sin(a+1.5)),(q[0]+r*cos(a),q[1]+r*sin(a)),(q[0]-3*cos(a+1.5),q[1]-3*sin(a+1.5))],13 if i%2 else 9,None)
    R=random.Random(12)
    for i in range(34):                                                    # glass and trim
        a=R.random()*2.6+.5;sp=5+R.random()*11;d=R.random()*1.2;v=max(0,t-d);px=158+j+cos(a)*sp*v;py=52-sin(a)*sp*v*.8+v*v*1.15;z=1.5+R.random()*3
        if v>0 and py<84:w=t*.9+i;g.poly([(px+z*cos(w),py+z*sin(w)),(px+z*cos(w+2.2),py+z*sin(w+2.2)),(px+z*cos(w+4),py+z*sin(w+4))],[9,12,14,10,9][i%5],None)
        elif v>0 and py>=84:g.poly([(px%256,82),(px%256+3,83),(px%256,84)],9,None)
    if t>4:
        for i in range(7):v=t-4-i*.6;r=3+v*1.3+(i%3)*2;v>0 and g.ell(x+44+sin(i*2.1+t*.2)*8,48-v*4.2,r,r*.8,[15,14,0][i%3],None)
def s_fall(g,t,n,ch):
    """over the edge: a long way down, very small"""
    g.bg(1);g.poly([(0,0),(256,0),(256,20),(0,30)],2,None);u=t/(n-1.)
    g.poly([(-4,-2),(104,-2),(96,14),(108,30),(92,50),(98,70),(84,92),(-4,92)],15,0,2);g.poly([(104,-2),(96,14),(108,30),(92,50),(98,70),(84,92),(72,92),(80,64),(74,44),(88,28),(78,12),(86,-2)],14,None)
    for i in range(5):g.line([(6+i*14,12+i*13),(30+i*12,8+i*14),(44+i*8,16+i*13)],0,1)
    w=5 if ch in(2,4,7) else 3 if ch==6 else 0;g.poly([(84,82),(256,78),(256,92),(84,92)],w,None)
    if t<11:
        q=min(1,t/10.);x=112+q*62;y=4+q*q*74;coupe(g,x,y+8,12-q*4,.35+q*1.5,1.,0,t)
        for i in range(5):g.poly([(x-22-i*7,y-8-i*9),(x-19-i*7,y-9-i*9),(x-20-i*7,y-5-i*9)],14,None)
        for i in range(4):g.line([(x-14+i*9,y-26-i*3),(x-16+i*9,y-44-i*3)],3 if ch!=6 else 2,1)
    else:
        v=t-10
        for i in range(9):a=-pi*(i+.5)/9;L=(10+(i%3)*8)*min(1,v/2.);X=174+cos(a)*L*1.3;Y=80+sin(a)*L*1.5+max(0,v-3)*3;g.poly([(172+i*.5,82),(X,Y),(177+i*.5,82)],9 if w==5 else 14 if i%2 else 15,None)
        for i in range(5):g.ell(174+(i-2)*(7+v*2),80-(i%2)*4,6+v,3+v*.5,[6,9][i%2] if w==5 else [15,14][i%2],None)
def tyre(g,x,y,r,a,glow=False,P=(0,14,15,13,9)):
    k,h,md,l,wh=P;g.ell(x,y,r,r,k,md,2);g.ell(x,y,r*.93,r*.93,None,md,1)
    for i in range(18):q=a+i*pi/9;g.line([(x+r*.86*cos(q),y+r*.86*sin(q)),(x+r*.98*cos(q+.06),y+r*.98*sin(q+.06))],md,2)
    g.ell(x,y,r*.64,r*.64,md,k,2)
    if glow:g.ell(x,y,r*.5,r*.5,10,l,2)
    for i in range(5):
        q=a+i*2*pi/5;g.poly([(x+r*.14*cos(q-.8),y+r*.14*sin(q-.8)),(x+r*.6*cos(q-.2),y+r*.6*sin(q-.2)),(x+r*.6*cos(q+.2),y+r*.6*sin(q+.2)),(x+r*.14*cos(q+.8),y+r*.14*sin(q+.8))],h,k,1);g.line([(x+r*.2*cos(q-.1),y+r*.2*sin(q-.1)),(x+r*.56*cos(q-.14),y+r*.56*sin(q-.14))],wh,1)
    g.ell(x,y,r*.15,r*.15,h,k,1)
def arch(g,x,y,r):                                                        # wing of the car around a wheel
    g.poly([(-4,-4),(260,-4),(260,46),(x+r*1.3,48)]+[(x+r*1.13*cos(q),y+r*1.13*sin(q)) for q in [-i*pi/12 for i in range(1,12)]]+[(x-r*1.3,50),(-4,52)],10,0,2)
    g.poly([(-4,28),(260,22),(260,46),(x+r*1.3,48)]+[(x+r*1.13*cos(q),y+r*1.13*sin(q)) for q in [-i*pi/12 for i in range(1,12)]]+[(x-r*1.3,50),(-4,52)],11,None);g.line([(-4,12),(260,6)],9,2);g.line([(-4,27),(260,21)],0,2);g.line([(228,-4),(224,46)],0,2)
def s_brakewheel(g,t,n,ch):
    """locked wheel, disc glowing, rubber burning off"""
    g.bg(0);g.poly([(0,70),(256,66),(256,90),(0,90)],7,None);x=112+[0,3,-2,2,-1,1,0][min(t,6)];arch(g,x,54,31);tyre(g,x,54,31,.4,t>1)
    for i in range(5):q=(i*66+t*30)%330-40;g.line([(q,80+i%3*3),(q+34,80+i%3*3)],8,2)
    R=random.Random(2)
    for i in range(12):
        v=t+1-i*.35
        if v>0:g.ell(x-24-v*11-R.random()*26,80-v*2.4*R.random()-(i%4)*2,3+v*1.5+R.random()*3,2.5+v*1.1,[14,15,15][i%3],None)
    for i in range(9):v=(t*1.7+i*.9)%4;g.line([(x-10-v*18,82-v*(2+i%4)),(x-16-v*19,81-v*(2+i%4))],13 if i%2 else 9,1)
def s_boostwheel(g,t,n,ch):
    """rear quarter: tyre digs in, twin pipes light up"""
    g.bg(0);g.poly([(0,70),(256,66),(256,90),(0,90)],7,None);arch(g,164,54,30);tyre(g,164,54,30,t*1.1)
    g.poly([(0,34),(92,40),(92,62),(0,58)],0,None);g.poly([(40,60),(104,62),(104,69),(40,67)],14,0,1)
    for d in(0,1):
        g.poly([(28+d*4,58+d*9),(60,58+d*9),(60,65+d*9),(28+d*4,65+d*9)],15,0,1);L=(16+t*7)*(1 if (t+d)%2 else .72)
        g.poly([(30,57+d*9),(30-L*.5,55+d*9),(30-L,62+d*9),(30-L*.5,67+d*9),(30,66+d*9)],13,None);g.poly([(30,59+d*9),(30-L*.55,61+d*9),(30,65+d*9)],9,None)
    for i in range(6):q=(i*56-t*40)%320-40;g.line([(q,79+i%3*4),(q+46,79+i%3*4)],8,2)
    for i in range(8):v=t+1-i*.4;v>0 and g.ell(140-v*15-(i*37)%30,82-(i*5)%9-v,3+v+(i*3)%4,2.4+v*.8,[15,14][i%2],None)
def s_stuck(g,t,n,ch):
    """front wheel wedged between rail and sleeper, spinning"""
    g.bg(3);j=(t%2)*2;g.poly([(0,64),(256,60),(256,90),(0,90)],7,None)
    arch(g,120+j,46,29);tyre(g,120+j,48,29,t*1.4)
    for i in range(5):q=i*62-20;g.poly([(q,74),(q+30,73),(q+22,90),(q-12,90)],8,0,1)
    g.poly([(0,70),(256,64),(256,69),(0,76)],14,0,1);g.line([(0,71),(256,65)],9,1);g.poly([(0,82),(256,76),(256,80),(0,87)],14,0,1)
    for i in range(12):v=(t*1.3+i*.7)%5;g.line([(104-v*15,70-v*(3+i%4)+v*v*.9),(98-v*16,69-v*(3+i%4)+v*v*.9)],13 if i%2 else 9,1 if i%3 else 2)
    for i in range(4):v=(t+i*2)%8;g.ell(80-v*8,66-v*3-i*2,4+v*1.4,3+v,14 if i%2 else 2,None)
def s_claw(g,t,n,ch):
    """it has the crate, and the car with it"""
    place(g,2 if ch==0 else 4,t//4,66,0);j=[0,2,-1,1][t%4];up=6+3*sin(t*pi/8);x=128+j;y=84-up
    g.poly([(0,82),(256,80),(256,90),(0,90)],7,None);g.line([(0,82),(256,80)],9,1)
    coupe(g,x+12,y,27,-.06+.03*sin(t*pi/4),1.,0,t*2)
    top=y-82;g.poly([(x-26,-6),(x+14,-6),(x+16,top+22),(x-28,top+22)],14,0,2);g.poly([(x-26,-6),(x-8,-6),(x-8,top+22),(x-28,top+22)],15,None);g.ell(x-6,top+25,22,8,15,0,2);g.ell(x-6,top+23,5,4,11,0,1)
    for s in(-1,1):
        g.poly([(x-6+s*14,top+22),(x-6+s*34,top+30),(x-6+s*36,top+48),(x-6+s*20,top+60),(x-6+s*13,top+56),(x-6+s*24,top+44),(x-6+s*20,top+34),(x-6+s*8,top+30)],14 if s>0 else 15,0,2);g.line([(x-6+s*30,top+31),(x-6+s*32,top+46)],9,1)
    for i in range(8):v=(t+i*1.7)%5;g.line([(x-10+(i-4)*7,top+56+v*v*.9),(x-9+(i-4)*7,top+60+v*v*.9)],13,1)
    for i in range(5):v=(t+i*1.6)%8;g.ell(x-30-v*7,82-i%2*3,4+v,2+v*.6,[14,15][i%2],None)
def s_blind(g,t,n,ch):
    """lamplight straight into the great eye"""
    j=[0,3,-2,1][t%4] if t<12 else 0;g.bg(0);g.poly([(0,0),(256,0),(256,90),(0,90)],15,None);g.poly([(30,0),(226,0),(246,90),(10,90)],14,None)
    for i in range(6):g.line([(20+i*44,0),(14+i*46,90)],0,1)
    cx,cy=128+j,44;g.ell(cx,cy,60,42,0,14,2);op=max(.12,1-max(0,t-4)/9.)
    g.ell(cx,cy,52,37*op,11,0,2);g.ell(cx,cy,34,28*op,10,None);g.ell(cx,cy,20+min(t,6)*2,18*op,13,None);g.ell(cx,cy,10+min(t,8)*2,11*op,9,None)
    for i in range(10):a=i*pi/5+.2;g.line([(cx+53*cos(a),cy+38*op*sin(a)),(cx+60*cos(a),cy+42*sin(a))],0,4)
    if t<11:g.poly([(-4,88),(-4,62),(cx-10,cy-7),(cx+4,cy+7)],9,None);g.poly([(-4,95),(-4,86),(cx-2,cy+4),(cx+6,cy+9)],13,None)
    if t>7:
        for i in range(5):L=[(cx-40+i*20,cy-30)];[L.append((L[-1][0]+(-1)**(q+i)*7,L[-1][1]+9)) for q in range(3)];g.line(L,13 if t%2 else 9,1)
def s_sink(g,t,n,ch):
    """the Dredge goes down by the head, light still in it for a while"""
    g.bg(1);g.poly([(0,20),(256,14),(256,60),(0,60)],2,None);g.poly([(0,46),(256,44),(256,60),(0,60)],3,None);u=min(1,t/36.);c=g.c
    c.save();c.translate(150,58+u*34);c.rotate(.08+u*.42);g.poly([(-64,20),(-54,-26),(-30,-40),(34,-40),(60,-22),(68,20)],15,0,2);g.poly([(-10,-40),(34,-40),(60,-22),(68,20),(10,20)],14,None);g.poly([(-22,-40),(-16,-58),(18,-58),(22,-40)],14,0,2)
    g.ell(-14,-16,19,16,0,14,1);r=[11,15,11,0][min(3,int(u*3.4))];g.ell(-14,-16,13,11,r,None)
    if u<.55:g.ell(-14,-16,5,4,13,None)
    for s in(-1,1):g.line([(s*56,-18),(s*78,-52),(s*60,-74)],0,9);g.line([(s*56,-18),(s*78,-52),(s*60,-74)],14,5)
    c.restore()
    p=[(-10,100)]+[(x,60+sin(x*.05+t*pi/16)*3) for x in range(-10,275,9)]+[(270,100)];g.poly(p,5,6,1)
    for i in range(12):a=(i*37+t*5)%130;g.ell(86+a,62+(i%3)*4,3+(i+t//2)%4,2,9 if i%2 else 6,None)
    g.poly([(-4,74),(256,68),(256,92),(-4,92)],7,None);g.line([(-4,74),(256,68)],9,2);coupe(g,46,82,12,-.02,0,0,0,True)
def s_headlights(g,t,n,ch):
    """no lens, so: a car at the end of a jetty with its lights on"""
    g.bg(1);g.poly([(0,34),(256,30),(256,56),(0,56)],2,None);g.poly([(0,56),(256,56),(256,90),(0,90)],5,None)
    f=t//4%2
    g.poly([(106,68),(262,40-f),(262,78+f)],3,None);g.poly([(106,68),(262,49),(262,69)],13,None);g.poly([(106,68),(262,56),(262,62)],9,None)
    for x,k in((232,.42),(196,.24)):ship(g,x-t*.25,57+sin(t*pi/8+x),k,sin(t*pi/8)*.05,1)
    for i in range(7):q=(i*43+t*2)%270-10;g.line([(q,70+i*3),(q+22,70+i*3)],6,1)
    g.poly([(-4,74),(116,74),(120,79),(-4,80)],14,0,1)
    for q in(10,44,78,108):g.line([(q,79),(q,92)],15,5)
    coupe(g,64,74,20,0,0,0,0,False,True)
    x=14;g.blob([(x-7,76),(x-6,56),(x,52),(x+6,56),(x+7,76)],0,15,1);g.ell(x,48,5,6,0,15,1);g.line([(x+5,58),(x+8,74)],14,1)
def s_station(g,t,n,ch):
    """mile 188: one working lamp, one car, five minutes"""
    g.bg(0);g.poly([(0,40),(256,36),(256,62),(0,62)],1,None);g.poly([(0,54),(256,52),(256,62),(0,62)],3,None)
    R=random.Random(7)
    for i in range(26):x,y=R.random()*256,R.random()*34;g.poly([(x,y),(x+1,y),(x+1,y+1),(x,y+1)],9 if i%4 else 14,None)
    g.poly([(0,62),(256,60),(256,90),(0,90)],6,None);g.ell(150,76,92,13,8,None);g.ell(150,75,62,8,14,None)
    g.poly([(96,18),(206,14),(210,22),(94,26)],14,0,1);g.poly([(94,26),(210,22),(210,25),(94,29)],0,None);g.line([(112,26),(112,72)],14,3);g.line([(192,23),(192,70)],14,3);g.poly([(132,25),(170,24),(168,27),(134,28)],13,None)
    g.poly([(172,48),(186,48),(186,72),(172,72)],11,0,1);g.poly([(174,51),(184,51),(184,58),(174,58)],9,0,1);g.line([(186,54),(191,60),(189,68)],0,2)
    coupe(g,132,77,15,0,0,0,0,False,False)
    x=88;g.blob([(x-6,78),(x-6,58),(x,54),(x+6,58),(x+6,78)],0,None);g.ell(x,50,4.5,5.5,0,None);g.line([(x+5,57),(x+7,70)],10,1);g.line([(x-4,60),(x+4,64),(x+8,61)],0,3);g.poly([(x+7,58),(x+11,58),(x+11,62),(x+7,62)],9,None)
    for i in range(3):v=(t/2+i*2.7)%8;g.poly([(x+9+sin(v+i)*2,55-v*2),(x+11+sin(v+i)*2,55-v*2),(x+10+sin(v+i)*2,52-v*2)],14,None)
    g.line([(232,30),(232,68)],14,2);g.poly([(218,24),(250,23),(250,38),(218,39)],0,14,1);g.poly([(222,28),(225,28),(225,35),(222,35)],13,None);[g.ell(233+i*9,30+q*4,2.4,2,None,13,1) for i in(0,1) for q in(0,1)]
def s_watch(g,t,n,ch):
    """her watch, close enough to hear"""
    g.bg(INK);g.poly([(0,0),(256,0),(256,14),(0,30)],B1,None)
    g.poly([(-4,30),(70,18),(186,16),(260,26),(260,76),(180,82),(70,80),(-4,72)],SK,INK,2);g.poly([(-4,56),(70,58),(180,60),(260,54),(260,76),(180,82),(70,80),(-4,72)],SD,None)
    g.poly([(196,8),(262,0),(262,90),(200,90)],JK,INK,2);g.poly([(196,8),(212,6),(216,90),(200,90)],INK,ST,1);g.line([(232,10),(238,84)],INK,1)
    g.poly([(98,4),(150,4),(152,90),(96,90)],INK,ST,1);g.line([(104,6),(103,88)],ST,1);g.line([(144,6),(145,88)],ST,1)
    g.ell(124,46,38,36,ST,INK,2);g.ell(124,46,38,36,None,GY,1,pi*1.05,pi*1.6);g.ell(124,46,31,29,WH,INK,2);g.poly([(161,42),(168,42),(168,50),(161,50)],GY,INK,1)
    for i in range(12):a=i*pi/6;g.line([(124+27*cos(a),46+25*sin(a)),(124+(21 if i%3==0 else 24)*cos(a),46+(19.5 if i%3==0 else 22)*sin(a))],INK,2 if i%3==0 else 1)
    a=-pi/2+(9.93)*pi/6;g.line([(124,46),(124+13*cos(a),46+12*sin(a))],INK,4);a=-pi/2+56*pi/30;g.line([(124,46),(124+21*cos(a),46+19*sin(a))],INK,3)
    a=-pi/2+(t//2%8)*pi/30+.6;g.line([(124-5*cos(a),46-5*sin(a)),(124+24*cos(a),46+22*sin(a))],RD,1);g.ell(124,46,2.5,2.5,INK,None)
    g.line([(104,26),(118,60)],GY,1);g.line([(118,60),(114,72)],GY,1)                                    # cracked crystal, never fixed
def s_lenscrack(g,t,n,ch):
    s_lens(g,t,n,ch);c=(140,34)
    for i,(x,y) in enumerate([(166,18),(170,52),(136,76),(108,62),(98,36),(122,12)]):
        mx,my=(c[0]+x)/2+(-1)**i*4,(c[1]+y)/2+3;g.line([c,(mx,my),(x,y)],INK,3);g.line([c,(mx,my),(x,y)],WH,1)
def fork(g,t,L,R_,lo,ro):
    """headlights find a sign at a split in the road"""
    f=t//4%2;g.bg(INK);g.poly([(0,34),(256,34),(256,46),(0,46)],B1,None);g.poly([(0,46),(256,46),(256,90),(0,90)],INK,None)
    g.poly([(92,90),(164,90),(142,58),(120,52),(20,46),(4,46),(100,60)],ST,None);g.poly([(164,90),(142,58),(150,52),(236,46),(254,46),(170,60)],ST,None);g.poly([(128,90),(132,90),(132,74),(130,74)],WH,None)
    g.poly([(98,86),(158,86),(140,60),(116,60)],GY if f else HL,None);g.poly([(112,60),(144,60),(130,52)],JK,WH,1);g.line([(6,47),(100,59)],WH,1);g.line([(252,47),(170,59)],WH,1);g.line([(20,45),(112,51)],WH,1);g.line([(236,45),(148,51)],WH,1)
    lo(g);ro(g)
    for x in(84,172):g.line([(x,20),(x,58)],INK,5);g.line([(x,20),(x,58)],GY,2)
    g.poly([(44,8),(122,8),(122,25),(44,25),(34,16)],JK,WH,1);g.poly([(134,8),(212,8),(222,16),(212,25),(134,25)],JK,WH,1)
    for s,x0 in((L,50),(R_,140)):
        for n,ch in enumerate(s):GL(g,ch,x0+n*8,13)
_f=None
def GL(g,ch,x,y):                                                       # the game's own 5x7 letters, on a sign
    global _f
    if _f is None:
        import re;_f=re.search(r'FONT="([^"]+)"',open('tools/assets.py').read()).group(1).split()
    h=_f[ord(ch)-32]
    for i in range(5):
        c=int(h[i*2:i*2+2],16)
        for j in range(7):
            if c>>j&1:g.c.rectangle(x+i,y+j,1,1)
    g.col(WH);g.c.fill()
def s_forkA(g,t,n,ch):
    def sea(g):g.poly([(0,40),(60,40),(60,46),(0,46)],B3,None);g.line([(6,43),(24,43)],WH,1)
    def hill(g):g.poly([(180,46),(196,30),(230,26),(256,32),(256,46)],INK,None);g.poly([(226,46),(226,39),(232,35),(238,39),(238,46)],LT,None)
    fork(g,t,"COAST","TUNNEL",sea,hill)
def s_forkB(g,t,n,ch):
    def port(g):[g.poly([(8+i*16,46),(8+i*16,46-h),(20+i*16,46-h),(20+i*16,46)],INK,None) or g.poly([(11+i*16,42),(13+i*16,42),(13+i*16,44),(11+i*16,44)],LT,None) for i,h in enumerate((12,7,15,9))]
    def rail(g):[g.line([(186+i*14,46),(193+i*14,34),(200+i*14,46)],GY,1) for i in range(5)];g.line([(184,34),(256,34)],GY,1)
    fork(g,t,"HARBOR","VIADUCT",port,rail)
def lens(g,x,y,k,t,lit):
    g.ell(x,y,k*1.2,k*1.2,ST);g.ell(x,y,k*1.03,k*1.03,INK)
    R=[1,.84,.69,.55,.42,.29,.16]
    for i,r in enumerate(R):g.ell(x,y,k*r,k*r,([RD,LT,LT,LT,WH,WH,WH][i] if lit else [JD,B1,B2,B1,B2,B3,WH][i]),INK if i<5 else None,1)
    g.ell(x,y,k*.77,k*.77,None,WH if lit else GY,2,pi*1.08,pi*1.42);g.ell(x,y,k*.48,k*.48,None,WH if lit else GY,1,pi*.1,pi*.35)
    for i in range(8):a=i*pi/4+.2;g.ell(x+cos(a)*k*1.115,y+sin(a)*k*1.115,1.6,1.6,GY,INK,1)
def s_lamp(g,t,n,ch):
    if t<2:g.bg(INK);g.poly([(0,70),(256,62),(256,88),(0,88)],B1,None);lens(g,128,44,36,t,False)
    else:
        g.bg(INK);w=min(1,(t-1)/3)
        for r,c in((150,B1),(98,B2),(66,B3)):g.ell(128,44,r*w,r*.62*w,c,None)
        g.poly([(0,40),(256,40),(256,48),(0,48)],LT,None);g.poly([(20,42),(236,42),(236,46),(20,46)],WH,None);lens(g,128,44,36,t,True)
def s_lens(g,t,n,ch):
    g.bg(INK);g.poly([(150,0),(256,0),(256,88),(196,88)],B1,None);lens(g,128,42,33,t,False)
    for s in(-1,1):g.line([(128+s*18,-4),(128+s*62,92)],INK,11);g.line([(128+s*18,-4),(128+s*62,92)],JK,7);g.poly([(128+s*41-6,40),(128+s*41+6,40),(128+s*41+6,51),(128+s*41-6,51)],GY,INK,1)
    x=(t*12)%240-30;g.c.save();g.path(E(128,42,33,33));g.c.clip();g.poly([(x+40,0),(x+48,0),(x+22,88),(x+14,88)],GY,None);g.c.restore()
def s_bram(g,t,n,ch,ex='talk'):
    g.bg(INK);f=(t//2%2)*2
    for r,c in((86+f,B1),(58+f,B2)):g.ell(202,62,r,r*.8,c,None)
    g.poly([(20,0),(26,0),(26,88),(20,88)],B1,None);g.poly([(0,30),(60,30),(60,33),(0,33)],B1,None)                 # dead window
    for i in range(4):g.line([(4+i*14+(t%4)*3,0),(-2+i*14+(t%4)*3,26)],ST,1)
    m=lambda a,b:(100+a*31,36+b*31);M=lambda L:[m(*q) for q in L]
    g.poly(M([(-2.4,3),(-2.1,1.6),(-1.0,1.1),(.3,1.55),(1.3,1.6),(1.7,3)]),JK);g.poly(M([(-2.4,3),(-2.1,1.6),(-1.0,1.1),(-.4,1.7),(-.6,3)]),JD,None)
    g.poly(M([(-1.15,1.25),(-.9,.6),(-.35,1.2),(-.1,1.8),(-.7,2.0)]),HR);g.poly(M([(.75,1.6),(.6,1.15),(.3,1.5),(-.1,1.8),(.4,2.0)]),ST)
    mm,MM=head(g,100,36,31,t,'talk' if ex=='talk' else 'closed',look=.3,who='bram',blink=t==6)
    g.blob(MM([(-.92,-.42),(-1.02,-.9),(-.75,-1.32),(-.2,-1.5),(.35,-1.4),(.74,-1.08),(.84,-.62)]),HR);g.poly(MM([(-.98,-.62),(.86,-.78),(.84,-.48),(-.92,-.32)]),HR)
    for i in range(9):g.line(MM([(-.85+i*.2,-.58-i*.015),(-.84+i*.2,-.38-i*.017)]),HL,1)
    g.line(MM([(.4,-1.34),(.76,-1.0)]),RIM,1)
    # lantern
    g.poly([(188,80),(218,80),(222,88),(184,88)],INK,ST,1);g.poly([(192,48),(214,48),(217,80),(189,80)],LT);g.blob([(203,76),(198,68),(203+f*.6,54),(208,68)],WH,None);g.line([(203,48),(203,80)],INK,1);g.poly([(188,48),(218,48),(210,38),(196,38)],INK,ST,1);g.ell(203,33,7,7,None,ST,2)
    if ex=='talk':g.poly([(146,56),(160,53),(164,78),(150,81)],INK,ST,1);g.line([(158,53),(164,26)],ST,2);[g.line([(150,60+i*3),(158,58+i*3)],ST,1) for i in range(4)];g.blob([(140,72),(150,64),(162,66),(164,76),(154,88),(140,88)],SK);[g.line([(151,67+i*5),(162,67+i*5)],INK,1) for i in range(3)]
def s_bramhappy(g,t,n,ch):s_bram(g,t,n,ch,'closed')
def s_machine(g,t,n,ch):
    """the Dredge: a hull too big for the frame, waking up"""
    g.bg(B1);g.poly([(0,64),(256,64),(256,88),(0,88)],INK,None)
    g.poly([(-10,88),(22,30),(70,8),(96,-10),(166,-10),(196,12),(240,26),(268,88)],SD);g.poly([(-10,88),(22,30),(70,8),(96,-10),(104,-10),(84,40),(70,88)],INK,None);g.poly([(240,26),(268,88),(214,88),(196,12)],SK,None)
    for i in range(9):g.line([(20+i*4,40+i*3),(34+i*5,88)],ST,1)
    for i in range(5):g.line([(200+i*8,24+i*7),(216+i*9,88)],INK,1)
    for y in(20,33,60,73):g.line([(76,y),(98,y-1)],INK,1);g.line([(162,y),(196,y+1)],INK,1)
    for i in range(6):g.poly([(84+i*15,76),(94+i*15,76),(91+i*15,96),(87+i*15,96)],ST,INK,1)
    g.ell(128,40,36,32,INK,GY,2);g.ell(128,40,31,27,ST,INK,1);op=min(1,max(0,(t-3)/6));r=22*op
    for i in range(8):a=i*pi/4+op*.9;g.line([(128+cos(a)*r,40+sin(a)*r*.88),(128+cos(a+.8)*31,40+sin(a+.8)*27)],INK,1)     # shutter blades
    if op>0:
        g.ell(128,40,r,r*.88,INK,GY,1);z=sin(t*pi/4)*3;g.ell(128+z,40,r*.55,r*.5,HL,None);g.ell(128+z,40,r*.34,r*.3,RD,None);g.ell(128+z,40,r*.13,r*.13,WH,None)
        g.line([(128-34*op,40),(128+34*op,40)],RD,1)
    for i in range(3):g.ell(48+i*9,58+i*3,1.5,1.5,LT if (t//2+i)%3==0 else ST,None)
def ship(g,x,y,k,rot,lit):
    c=g.c;c.save();c.translate(x,y);c.rotate(rot);c.scale(k,k)
    g.poly([(-44,-5),(-40,-3),(34,-3),(52,-10),(42,10),(-40,10)],HR,INK,1/k);g.line([(-42,1),(46,-2)],HL,1/k)
    g.poly([(-36,-3),(-14,-3),(-14,-12),(-18,-12),(-18,-20),(-34,-20)],ST,INK,1/k);g.poly([(-30,-20),(-24,-20),(-25,-29),(-30,-29)],INK,ST,1/k)
    for i in range(3):g.poly([(-32+i*5,-17),(-29+i*5,-17),(-29+i*5,-14),(-32+i*5,-14)],LT if lit else INK,None)
    for q in(2,22):g.line([(q,-3),(q,-24)],ST,1.6/k);g.line([(q,-22),(q+13,-8)],ST,1/k)
    for i in range(3):g.poly([(-8+i*13,-3),(2+i*13,-3),(2+i*13,-8),(-8+i*13,-8)],[SD,SK,HL][i],INK,1/k)
    c.restore()
def waves(g,t,y,a,col,ln,ph):
    p=[(-10,100)]+[(x,y+sin(x*.045+t*pi/16+ph)*a+sin(x*.11-t*pi/16+ph)*a*.4) for x in range(-10,275,9)]+[(270,100)];g.poly(p,col,ln,1)
def s_ships(g,t,n,ch,lit=0):
    g.bg(INK if not lit else B1)
    for i in range(6):g.ell(10+i*54,2+(i%2)*9,46,11,B1 if not lit else INK,None)
    if lit:
        a=-.35+t*.02;g.poly([(256,16),(256-300*cos(a),16-300*sin(a)-16),(256-300*cos(a),16-300*sin(a)+30)],B3,None);g.poly([(256,16),(256-300*cos(a),16-300*sin(a)-2),(256-300*cos(a),16-300*sin(a)+16)],GY,None)
    elif t in(8,12):
        g.ell(190,8,70,18,B3,None);L=[(196,0),(188,12),(198,19),(182,32),(186,46)];g.line(L,WH,2);g.line([(188,12),(172,24)],WH,1)
    waves(g,t,50,4,B2,None,0);ship(g,196,46+sin(t*pi/16)*3,.45,sin(t*pi/16)*.1,lit);waves(g,t,60,5,B1,GY,2)
    ship(g,84,54+sin(t*pi/16+2)*5,1.25,sin(t*pi/16+1)*.13,lit);waves(g,t,71,6,B1,B3,4);waves(g,t,82,5,INK,B2,1)
    if not lit:
        for i in range(14):x=(i*53+t*23)%290;y=(i*37+t*31)%100;g.line([(x,y),(x-4,y+12)],ST,1)
def s_shipslit(g,t,n,ch):s_ships(g,t,n,ch,1)
def s_goggles(g,t,n,ch):
    dark(g,t,8,7);p=min(1,max(0,(t-3)/5));k=40;m,M=tavi(g,118,42,k,t,'hard' if p<1 else 'wry',look=.3,gog=False);dy=p*.64
    g.poly(M([(-1.16,-.72+dy*.8),(-.35,-.8+dy),(-.35,-.66+dy),(-1.14,-.56+dy*.8)]),INK)
    for cx,rx in((-.12,.36),(.5,.24)):
        g.poly(M(E(cx,-.72+dy,rx+.05,.25)),ST);g.poly(M(E(cx,-.72+dy,rx-.03,.17)),JD);g.poly(M([(cx-.2,-.66+dy),(cx+.02,-.88+dy),(cx+.12,-.88+dy),(cx-.06,-.6+dy)]),LT,None)
    if t<12:q=m(-.55,-.62+dy);hand(g,q[0]-8,q[1]+6,16,.7,-1)
def s_dawn(g,t,n,ch):
    """last shot: from behind, on the gallery rail, first light"""
    g.bg(B1);g.poly([(0,34),(256,34),(256,58),(0,58)],B2,None);g.poly([(60,46),(256,46),(256,58),(60,58)],B3,None);y=56-min(t,30)*.3
    g.ell(186,y,17,17,WH,None);g.poly([(0,58),(256,58),(256,88),(0,88)],SD,None);g.poly([(0,58),(256,58),(256,61),(0,61)],B2,None)
    for i in range(8):w=26-i*2.6;g.line([(186-w+(t//4%2)*3,62+i*3),(186+w-(t//4%2)*3,62+i*3)],B3 if i%2 else WH,1)
    for x,k in((40,.24),(128,.17),(236,.2)):ship(g,x+t*.12,58,k,0,1)
    sw=sin(t*pi/8)*3;x=92                                    # coat, crop, goggles strap: silhouette with one lit edge
    g.blob([(x-30,96),(x-27,58),(x-16,44),(x,40),(x+16,44),(x+27,58),(x+30,96)],JD);g.poly([(x+10,42),(x+17,45),(x+28,58),(x+31,96),(x+22,96),(x+20,60)],JK,None);g.line([(x+18,46),(x+28,60),(x+31,90)],B3,1)
    g.poly([(x-8,30),(x+8,30),(x+10,45),(x-10,45)],SD);g.blob([(x-13,18),(x-11,6),(x,1),(x+11,6),(x+14,18),(x+10,31),(x-10,31)],HR);g.line([(x+12,9),(x+14,19),(x+10,29)],B3,1)
    [g.line([(x-12+i*4,16),(x-15+i*5+sw*.3,30),(x-16+i*5.2+sw*.6,42)],c,w,True) for i in range(7) for c,w in((INK,5),(HR,3))];g.line([(x+12,20),(x+16+sw*.5,38)],B3,1);g.poly([(x-14,42),(x+14,42),(x+18,50),(x-18,50)],JK)
    g.blob([(x-16,46),(x-40,50+sw),(x-58,47-sw),(x-60,53-sw),(x-38,58+sw),(x-16,53)],RD)
    for yy in(74,84):g.line([(0,yy),(256,yy)],INK,4);g.line([(0,yy-1),(256,yy-1)],ST,1)
    for q in range(-10,260,44):g.line([(q,72),(q,90)],INK,4)
def s_title(g,t,n,ch):
    g.bg(INK);a=-.62+t*.035
    if t<26:g.poly([(262,8),(262-340*cos(a),8-340*sin(a)-26),(262-340*cos(a),8-340*sin(a)+26)],B1,None)
    tavi(g,52,40,38,t,'hard',look=.5,gog=False)
def cockpit(g,t,ch,steer=0):
    """from the back seat, over her right shoulder; overlay in the scene palette"""
    K,SKc,SDc=0,10,11;hi,mid=14,15
    g.poly([(0,0),(256,0),(256,4),(0,4)],K,None);g.poly([(238,0),(256,0),(256,70),(251,62)],K,None);g.line([(238,4),(251,62)],mid,1)
    g.poly([(158,0),(204,0),(201,11),(161,11)],K,mid,1);g.line([(164,9),(198,9)],12,1)                          # mirror
    g.blob([(60,110),(70,72),(104,64),(136,61),(170,65),(212,68),(276,72),(276,110)],K,None);g.line([(84,68),(104,64),(136,61),(170,65),(212,68),(262,71)],hi,1,True)
    dial(g,128,74,10,8,.55,(K,mid,hi,13,11));dial(g,153,75,10,8,.4,(K,mid,hi,13,11))
    g.poly([(190,76),(232,78),(232,86),(190,84)],K,mid,1);g.line([(196,81),(224,82)],13,1);g.line([(212,79),(212,85)],hi,1)
    Wh=rim(g,120,96,42,29,0,5,.04,(K,mid,hi))
    for s_,q in((1,-.62),(-1,-2.35)):
        hx,hy=Wh(q)
        if s_>0:                                                                                            # near arm: sleeve, cuff, hand
            g.poly([(62,92),(96,80),(hx-9,hy+6),(hx+2,hy+13),(112,100),(60,110)],K,mid,1);g.line([(66,89),(97,79),(hx-8,hy+6)],hi,1)
            hand(g,hx,hy+1,11,.6,1,False,None,(SKc,SDc,hi,K,mid,hi,mid))
        else:hand(g,hx,hy+1,9,-.45,-1,False,None,(SDc,SDc,mid,K,mid,mid,mid))
    # seat, shoulder, head: mostly shadow, one lit contour from the windshield
    g.blob([(-20,110),(-14,76),(14,66),(34,64),(62,68),(80,78),(92,96),(94,112)],K,None);g.line([(56,66),(74,73),(86,86),(92,98)],hi,1,True);g.line([(60,72),(76,82),(82,96)],mid,1,True)
    g.poly([(30,42),(56,42),(62,70),(26,70)],K,None)
    g.blob([(26,36),(25,18),(35,7),(50,5),(63,11),(69,22),(67,32),(70,38),(66,41),(66,49),(58,56),(44,58),(30,52)],K,None)
    g.poly([(61,25),(67,24),(66,32),(69,38),(65,41),(65,48),(58,54),(56,44),(60,36)],SDc,None);g.line([(67,25),(66,32),(70,38),(66,41),(66,48),(59,55)],SKc,1)        # cheek, nose, jaw edge
    for i in range(8):
        x=24+i*4.6;L=[(30+i*4,12),(x-1,30),(x-3+i*.3,50),(x-4+i*.5,66+(i%3)*3)];g.line(L,K,6,True)
        if i%2:g.line(L[1:],mid,1,True)
    g.line([(52,6),(63,12),(68,21)],hi,1,True);g.line([(27,24),(62,17),(67,19)],mid,3)
    g.poly([(-10,40),(6,34),(16,40),(18,88),(-10,88)],K,mid,1)                                                 # headrest edge
SH={k[2:]:v for k,v in list(globals().items()) if k.startswith('s_')}
if __name__=='__main__':
    import sys;sys.path.insert(0,'tools')
    from palettes import PAL
    from PIL import Image
    SP=dict(bram=15,bramhappy=15,machine=16,ships=16,shipslit=16,dawn=17,title=11,station=18)
    SC={'jump','land','hit','fall','brakewheel','boostwheel','claw','stuck','blind','sink','headlights'}
    L=[('jump',2,1),('jump',7,2),('jump',10,6),('jump',8,4),('jump',6,7),('land',1,1),('land',3,2),('land',6,6),('hit',1,1),('hit',3,3),('hit',7,5),('hit',14,4),('fall',2,2),('fall',7,4),('fall',12,2),('fall',13,1),
     ('brake',0,1),('brake',3,3),('brakewheel',1,2),('brakewheel',5,3),('boost',0,1),('boost',4,4),('boostwheel',2,3),('boostwheel',5,1),('stuck',5,6),('claw',3,7),('claw',9,7),('blind',3,7),('blind',11,7),('sink',4,7),('sink',30,7),('headlights',6,4),
     ('station',4,4),('watch',4,4),('lenscrack',6,4),('forkA',4,1),('forkB',4,2)]
    im=Image.new('RGB',(4*260,(len(L)+3)//4*92))
    for i,(k,t,ch) in enumerate(L):
        g=G();SH[k](g,t,dict(jump=16,land=11,hit=16,fall=16,sink=44).get(k,16),ch);q=SP.get(k,ch if k in SC else 7+ch);p=np.array([[(c&3)*85,((c>>2)&3)*85,((c>>4)&3)*85] for c in PAL[q]],np.uint8)
        im.paste(Image.fromarray(p[g.out()]),(i%4*260,i//4*92))
    im.resize((im.width*3//2,im.height*3//2),0).save('shots/art.png')
