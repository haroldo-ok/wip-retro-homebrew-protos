"""Original story-scene art: the lantern-whale, a sunrise, the craft close up."""
import numpy as np
from art import ship,shipb,cut,tall,enc
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16
def whale(w,h,ph=0.0):
    y,x=np.mgrid[0:h,0:w]; u=(x+.5)/w; v=(y+.5)/h
    yc=.47+.05*np.sin(u*5.5+ph)*(u+.15)
    f=np.where(u<.27,np.sqrt(np.clip(1-((.27-u)/.265)**2,0,1)),np.clip(1-(np.clip(u-.27,0,1)/.62)**1.35,0.09,1)); f=np.where(u>.9,0,f)
    t=.27*f; dv=v-yc; d=dv/np.maximum(t,1e-3); dith=BAY[y%4,x%4]
    A=np.zeros((h,w),int); q=lambda a:np.clip(np.floor(a+dith),5,11).astype(int)
    # ribbed dorsal sail
    saw=((u-.26)*13)%1; sh=.19*np.sin(np.clip((u-.26)/.46,0,1)*np.pi)*(1-.55*saw)
    m=(u>.26)&(u<.72)&(dv<0)&(-dv<t+sh); A[m]=q(9.5-4*saw-3*np.clip((-dv-t)/.19,0,1))[m]; A[m&(saw<.13)]=11
    # tail flukes
    a=np.abs(dv); m=(u>.84)&(a<(u-.84)*2.5+.03)&(a>(u-.925)*4.2)&(a<.33); A[m]=q(9.5-a*9-(dv>0)*1.5)[m]
    # body
    m=(np.abs(d)<1)&(f>0); lit=10.9-5.2*np.clip((d+1)/2,0,1)**.9
    plate=((u*17+np.abs(d)*.8)%1)<.09; A[m]=q(lit)[m]; A[m&plate&(d<.3)&(u>.2)]-=1
    bel=m&(d>.36)&(u<.68); A[bel]=q(9.4-2.2*d)[bel]; g=((d*7)%1)<.3; A[bel&g]=6
    A[m&(np.abs(d-.36)<.05)&(u<.68)]=6
    A[m&(d>.86)]=5; A[m&(d<-.86)]=11
    A[m]=np.clip(A[m],5,11)
    mouth=m&(np.abs(d-(.42-u*1.6))<.055+.3/h)&(u<.19); A[mouth]=5
    # long pectoral fin
    s=(v-(yc+.15))/.37; cu=.31+s*.17+.02*np.sin(ph); hw=.075*(1-s*.85); m=(s>0)&(s<1)&(np.abs(u-cu)<hw)
    e=(u-cu)/np.maximum(hw,1e-3); A[m]=q(9.6-2.2*e-1.8*s)[m]; A[m&(e<-.72)]=11; A[m&(e>.78)]=5
    # lantern spots: the beast's song
    X=(x+.5); Y=(y+.5)
    for k in range(8):
        uu=.235+k*.078; j=min(w-1,int(uu*w)); cy=yc[0,j]*h-.18*t[0,j]*h; r=np.hypot(X-uu*w,Y-cy); R=h*.043*(1-k*.075)
        A[r<R+1]=5; A[r<R]=13; A[r<R*.68]=14; A[r<R*.36]=15
    ex=.115*w; ey=yc[0,int(ex)]*h-.02*h; r=np.hypot(X-ex,Y-ey); 
    A[r<h*.05]=5; A[r<h*.036]=15 ; A[np.hypot(X-ex+h*.008,Y-ey)<h*.016]=0
    return A
def sunrise():
    W,H=384,120; y,x=np.mgrid[0:H,0:W]; d=np.hypot(x-190,(y-560))-500; A=np.zeros((H,W),int); dith=BAY[y%4,x%4]
    r=np.hypot(x-216,y-62); A[r<25]=13; A[r<21]=14; A[r<17]=15       # sun behind the limb
    ang=np.arctan2(y-62,x-216); ray=(r>28)&(r<40)&(np.abs(np.sin(ang*8))<.18); A[ray]=13
    glow=np.exp(-((x-216)/95.)**2)
    m=d<0; v=10.9*np.exp(d/(9+16*glow)); A[m]=np.where(v+dith>5,np.clip(np.floor(v+dith),5,11),5)[m]
    A[(d<0)&(d>-2)]=11; A[(d>=0)&(d<1.2)&(A==0)]=8
    return A
def epx(a):
    h,w=a.shape; o=np.zeros((h*2,w*2),int); p=np.pad(a,1)
    for y in range(h):
        for x in range(w):
            P=p[y+1,x+1];U=p[y,x+1];R=p[y+1,x+2];L=p[y+1,x];D=p[y+2,x+1]
            o[2*y,2*x]=L if L==U and L!=D and U!=R else P; o[2*y,2*x+1]=U if U==R and U!=L and R!=D else P
            o[2*y+1,2*x]=D if D==L and D!=R and L!=U else P; o[2*y+1,2*x+1]=R if R==D and R!=U and D!=L else P
    return o
def small(ph):    # sprite palette version, 32x16
    a=whale(32,16,ph); lut=np.array([0,1,2,3,4,2,2,3,3,4,4,5,6,7,6,5]); o=lut[a]; return o
def extra_sprites():
    return [("SPR_BIG",epx(ship)),("SPR_BIG2",epx(shipb)),("SPR_POD",small(0)),("SPR_POD2",small(2.6))]
def picture(a,limit):
    """-> tiles, column-major ids (0 = parallax cell)"""
    h,w=a.shape; ts=[];ids=bytearray()
    for c in range(0,w,8):
        for r in range(0,h,8):
            t=a[r:r+8,c:c+8]
            if not t.any(): ids.append(0); continue
            e=enc(t)
            if e not in ts: ts.append(e)
            ids.append(ts.index(e)+1)
    assert len(ts)<=limit,len(ts); return ts,bytes(ids),w//8,h//8
