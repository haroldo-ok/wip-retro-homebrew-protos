# Pre-renders the craft, coils and landing ring from polygon meshes into SMS sprite tiles
import numpy as np, math
from PIL import Image
PAL=[(0,0,0),(3,3,3),(2,2,3),(1,1,2),(0,0,1),(3,1,1),(2,0,0),(1,0,0),(0,3,3),(0,2,2),(3,3,0),(3,2,0),(2,1,0),(3,3,2),(1,1,1),(2,2,2)]
P=np.array(PAL)/3.0; SS=6
def sphere(c,r,col,n=10):
    f=[];pt=lambda i,j:(c[0]+r[0]*math.sin(math.pi*i/n)*math.cos(2*math.pi*j/(2*n)),c[1]+r[1]*math.cos(math.pi*i/n),c[2]+r[2]*math.sin(math.pi*i/n)*math.sin(2*math.pi*j/(2*n)))
    for i in range(n):
        for j in range(2*n):
            f.append(([pt(i,j),pt(i+1,j),pt(i+1,j+1),pt(i,j+1)],col(i,j) if callable(col) else col))
    return f
def torus(c,R,t,col,n=20,m=8,up=True):
    f=[]
    def pt(i,j):
        a=2*math.pi*i/n;b=2*math.pi*j/m;q=R+t*math.cos(b)
        return (c[0]+q*math.cos(a),c[1]+(t*math.sin(b) if up else q*math.sin(a)),c[2]+(q*math.sin(a) if up else t*math.sin(b)))
    for i in range(n):
        for j in range(m): f.append(([pt(i,j),pt(i,j+1),pt(i+1,j+1),pt(i+1,j)],col))
    return f
def tri(a,b,c,col): return [([a,b,c],col)]
def render(faces,yaw,roll,elev,w,h,scale,oy,sy=1.0):
    W,H=w*SS,h*SS;img=np.zeros((H,W,3));z=np.full((H,W),-1e9);al=np.zeros((H,W))
    cy,syw=math.cos(yaw),math.sin(yaw);cr,sr=math.cos(roll),math.sin(roll);ce,se=math.cos(elev),math.sin(elev)
    L=np.array([-.45,.75,-.5]);L/=np.linalg.norm(L)   # light from upper-left, camera side
    yy,xx=np.mgrid[0:H,0:W]+.5
    for pts,col in faces:
        q=[]
        for x,y,d in pts:
            y*=sy;x,y=x*cr+y*sr,-x*sr+y*cr
            x,d=x*cy+d*syw,-x*syw+d*cy
            y2=y*ce+d*se;d2=d*ce-y*se
            q.append((x,y2,d2))
        q=np.array(q);n=np.cross(q[1]-q[0],q[-1]-q[0])
        if np.linalg.norm(n)<1e-9:n=np.cross(q[2]-q[1],q[0]-q[1]) if len(q)>3 else n
        k=np.linalg.norm(n)
        if k<1e-9:continue
        n/=k
        if n[2]>0:n=-n
        sh=.42+.7*max(0,n@L)
        sx=(q[:,0]*scale+w/2)*SS;sy_=(oy-q[:,1]*scale)*SS
        for t in range(1,len(q)-1):
            i=[0,t,t+1];X=sx[i];Y=sy_[i];Z=-q[i,2]
            x0,x1=max(0,int(X.min())),min(W,int(X.max())+2);y0,y1=max(0,int(Y.min())),min(H,int(Y.max())+2)
            if x0>=x1 or y0>=y1:continue
            D=(Y[1]-Y[2])*(X[0]-X[2])+(X[2]-X[1])*(Y[0]-Y[2])
            if abs(D)<1e-9:continue
            gx=xx[y0:y1,x0:x1];gy=yy[y0:y1,x0:x1]
            a=((Y[1]-Y[2])*(gx-X[2])+(X[2]-X[1])*(gy-Y[2]))/D;b=((Y[2]-Y[0])*(gx-X[2])+(X[0]-X[2])*(gy-Y[2]))/D;c=1-a-b
            zz=a*Z[0]+b*Z[1]+c*Z[2];m=(a>=0)&(b>=0)&(c>=0)&(zz>z[y0:y1,x0:x1])
            z[y0:y1,x0:x1][m]=zz[m];img[y0:y1,x0:x1][m]=np.minimum(1,np.array(col)*sh);al[y0:y1,x0:x1][m]=1
    A=al.reshape(h,SS,w,SS).mean((1,3));I=img.reshape(h,SS,w,SS,3).sum((1,3))/np.maximum(al.reshape(h,SS,w,SS).sum((1,3)),1)[...,None]
    d=((I[:,:,None]-P[None,None,1:])**2).sum(-1).argmin(-1)+1
    o=np.where(A>.45,d,0)
    return o
WHT=(.95,.95,1.0);RED=(1,.22,.15);CY=(.1,1,1);GD=(1,.8,.1);DK=(.3,.3,.45)
def craft(spring):
    f=[]
    f+=sphere((0,9,0),(5.6,4.4,6.6),lambda i,j:RED if (j%10) in(4,5) and i<7 else WHT)   # shell with a red dorsal stripe
    f+=sphere((0,9.4,5.6),(2.6,2.2,2.6),CY,6)                                              # visor (points forward)
    for s in(-1,1):
        f+=tri((s*4.5,9.5,2),(s*11,12.5,-4.5),(s*4.5,8.5,-4),RED)                          # swept wing fins
        f+=tri((s*4.5,8,2),(s*11,12.5,-4.5),(s*4.5,8,-4),DK)
        f+=sphere((s*2.6,8.6,-5.8),(1.4,1.4,1.4),GD,5)                                     # tail lamps
    for k in range(3): f+=torus((0,1+k*1.9*spring,0),3.4-.3*k,.75,GD,14,5)                 # spring foot
    return f
def tiles(im,cols,rows):  # 8x16 sprite order
    o=b''
    for c in range(cols):        # column by column
        for r in range(rows):
            for k in(0,1):
                for y in range(8):
                    row=im[r*16+k*8+y,c*8:c*8+8]
                    for p in range(4): o+=bytes([sum(((int(v)>>p)&1)<<(7-i) for i,v in enumerate(row))])
    return o
out=b'';prev=[]
for sq in(0,1):
    m=craft(1.35 if not sq else .55)
    for el in(38,22,7):
        for yw in(-2,-1,0,1,2):
            im=render(m,math.radians(yw*13),math.radians(yw*9),math.radians(el),24,32,1.06,29 if el>30 else 30,1 if not sq else .86)
            out+=tiles(im,3,2);prev.append(im)
assert len(out)==30*384
ring=[]
for k in range(8):
    a=k*math.pi/8
    big=torus((0,0,0),5.2,1.7,GD,20,8,False)
    for sc,w in((1.0,16),(.72,16),(.46,8)):
        im=render(big,a+.2,0,math.radians(15),w,16,sc,8);ring.append((im,w))
        t=tiles(im,w//8,1);out+=t;prev.append(np.pad(im,((0,16),(0,24-w))))
assert len(out)==30*384+8*320
s=torus((0,0,0),6.3,1.0,WHT,24,6);im=render(s,0,0,math.radians(30),16,16,1.0,8);im=np.where(im>0,np.where(im>2,2,1),0)
out+=tiles(im,2,1);prev.append(np.pad(im,((0,16),(0,8))))
G={'A':'0E11111F111111','B':'1E11111E11111E','C':'0E11101010110E','D':'1E11111111111E','E':'1F10101E10101F','F':'1F10101E101010','G':'0E11101713110F','H':'1111111F111111','I':'0E04040404040E','J':'0702020202120C','K':'11121418141211','L':'1010101010101F','M':'111B1515111111','N':'11191915131311','O':'0E11111111110E','P':'1E11111E101010','Q':'0E11111115120D','R':'1E11111E141211','S':'0F10100E01011E','T':'1F040404040404','U':'1111111111110E','V':'11111111110A04','W':'11111115151B11','X':'11110A040A1111','Y':'11110A04040404','Z':'1F01020408101F',
'0':'0E11131519110E','1':'040C040404040E','2':'0E11010204081F','3':'1F01020601110E','4':'02060A121F0202','5':'1F101E0101110E','6':'0608101E11110E','7':'1F010204080808','8':'0E11110E11110E','9':'0E11110F01020C',' ':'00000000000000','/':'01010204081010','!':'04040404040004',':':'00040400040400','-':'0000001F000000','.':'00000000000404'}
ORDER=' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/!:-.'
for ch in ORDER:
    b=bytes.fromhex(G[ch]);out+=bytes([0]+[v<<1 for v in b])
arrows=[[0x10,0x38,0x7C,0xFE,0x38,0x38,0x38,0],[0x7E,0x1E,0x3E,0x7E,0xFA,0x70,0x20,0],[0x10,0x18,0xFC,0xFE,0xFC,0x18,0x10,0]]
for a in arrows: out+=bytes(a)
open('build/spr.bin','wb').write(out);print(len(out),len(ORDER))
S=Image.new('P',(24*15,32*4))
for i,im in enumerate(prev): S.paste(Image.fromarray(im.astype(np.uint8)),((i%15)*24,(i//15)*32))
S.putpalette(sum([[c*85 for c in p] for p in PAL],[]));
pp=S.getpalette();pp[0:3]=[60,60,110];S.putpalette(pp);S.convert('RGB').resize((24*15*3,32*4*3),0).save('shots/spr.png')
open('src/sprpal.h','w').write('static const unsigned char spr_pal[16]={'+','.join(str(r|g<<2|b<<4) for r,g,b in PAL)+'};\n')

# outline masks: drawn in white where a platform hides the craft (rows 14-31, column by column)
g=[]
for im in prev[:30]:
    m=np.pad(im>0,1);assert not m[1:15].any()
    o=(m&~(np.roll(m,1,0)&np.roll(m,-1,0)&np.roll(m,1,1)&np.roll(m,-1,1)))[1:-1,1:-1]
    for c in range(3):
        for y in range(14,32): g.append(sum(int(o[y,c*8+i])<<(7-i) for i in range(8)))
open('src/outline.h','w').write('/* generated by tools/sprites.py */\nstatic const unsigned char outline[1620]={'+','.join(map(str,g))+'};\n')
