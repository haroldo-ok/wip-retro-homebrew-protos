import numpy as np, math, os
from scipy.spatial import ConvexHull
from PIL import Image, ImageDraw, ImageFont
G='gen/'
def db(a): return '\n'.join('\t.db '+','.join(str(int(v)&255) for v in a[i:i+16]) for i in range(0,len(a),16))
def cb(name,a): return 'const unsigned char %s[%d]={\n%s};\n'%(name,len(a),',\n'.join(','.join(str(int(v)&255) for v in a[i:i+24]) for i in range(0,len(a),24)))
# ---------------- fixed tables at 0x7500 -----------------
q=[(n*n*2)&0xffff for n in list(range(128))+list(range(-128,0))]
S=[(n*n//4+128) for n in range(256)]
D=[(n*n//4) for n in list(range(128))+list(range(-128,0))]
col=[(0xD0+(x>>3))&255 for x in range(256)]
lm=[0xFF>>(x&7) for x in range(256)]
rm=[0xFF&~(0xFF>>(x&7)) for x in range(256)]
star=[]
for y in range(8):
  for x in range(8):
    f=0;xx=x;yy=y
    if x>3: f|=2;xx=7-x
    if y>3: f|=4;yy=7-y
    star+= [1+yy*4+xx, f]
kk=[min(127,round(k*k*.00632)) for k in range(128)]
q8=[int(n*n/128+.5)&255 for n in list(range(128))+list(range(-128,0))]
t=q8+[v&255 for v in q]+[v>>8 for v in q]+[v&255 for v in S]+[v>>8 for v in S]+[v&255 for v in D]+[v>>8 for v in D]+col+lm+rm+star+kk
open(G+'tables.s','w').write('\t.module tables\n\t.area _TABS (ABS)\n\t.org 0x7400\n'+db(t)+'\n')
# slope bank: page dy, entry dx*2 -> dx*256/dy
sl=bytearray(16384)
for dy in range(1,64):
  for dx in range(128):
    v=min(32767,round(dx*256/dy)); sl[dy*256+dx*2]=v&255; sl[dy*256+dx*2+1]=v>>8
open(G+'bank2.c','w').write(cb('slope_tab',sl))
# star displacement: 64 q (-16..47) x 64 entries ; v=signed(x>>2)
st=[]
for qi in range(64):
  qq=qi-16
  if qi>=48: qq=(qi-47)*12+31
  for i in range(64):
    v=(i if i<32 else i-64)*4+2
    r=round(v*qq) ; r=max(-32768,min(32767,r))
    st+=[r&255,(r>>8)&255]
# ---------------- models --------------------
def model(name,pairs,singles,fins=[],decals=[],scale=1.0):
  P=[];
  for p in pairs: P+=[(p[0],p[1],p[2]),(-p[0],p[1],p[2])]
  for s in singles: P.append((0,s[0],s[1]))
  ext=[]; nhp=len(P)
  # extra vertices for fins/decals given as pair-coords lists; mirrored automatically
  allv=[tuple(p) for p in pairs]; sing=[tuple(s) for s in singles]
  np1=len(allv); ns1=len(sing)
  for f in fins+decals:
    for v in f['v']:
      if v[0]==0:
        if (v[1],v[2]) not in sing: sing.append((v[1],v[2]))
      else:
        a=(abs(v[0]),v[1],v[2])
        if a not in allv: allv.append(a)
  V=[]
  for A1,B1 in ((allv[:np1],sing[:ns1]),(allv[np1:],sing[ns1:])):
    for p in A1: V+=[(p[0],p[1],p[2]),(-p[0],p[1],p[2])]
    for s in B1: V.append((0,s[0],s[1]))
  A=np.array(V,float); m=np.linalg.norm(A,axis=1).max(); 
  sc=62/m
  hp=np.array(P,float); h=ConvexHull(hp); faces={}
  for simp,eq in zip(h.simplices,h.equations):
    k=None
    for kk_ in faces:
      if np.dot(kk_[:3],eq[:3])>0.9995 and abs(kk_[3]-eq[3])<1.0: k=kk_
    if k is None: k=tuple(eq); faces[k]=set()
    faces[k]|=set(int(i) for i in simp)
  idx=lambda v: V.index(tuple(v))
  def order(ids,n,pts):
    # clockwise on screen when facing viewer (x right,y down,z in): normal n points to viewer(-z)
    c=np.mean([pts[i] for i in ids],axis=0); n=np.array(n[:3]); 
    u=np.array(pts[ids[0]])-c; u/=np.linalg.norm(u); w=np.cross(n,u)
    ang=lambda i: math.atan2(np.dot(np.array(pts[i])-c,w),np.dot(np.array(pts[i])-c,u))
    return sorted(ids,key=ang)
  hull=[]
  for eq,ids in faces.items():
    ids=[idx(P[i]) for i in ids]; ids=order(ids,eq,V)
    hull.append((np.array(eq[:3]),ids))
  # verify winding sign on screen: view from -n
  def fix(n,ids):
    a,b,c=[np.array(V[i],float) for i in ids[:3]]
    # n·((b-a)x(c-a)) : for viewer at -z, n=(0,0,-1): cw on screen (y down) => cross2d>0 => z comp of cross >0 => dot n <0
    if np.dot(n,np.cross(b-a,c-a))>0: ids=ids[::-1]
    return ids
  out=[]  # (cond,n,mat,ids)
  hull=[(n,fix(n,i)) for n,i in hull]
  def parent(pt_n):  # hull face with normal closest to hint
    return max(range(len(hull)),key=lambda i:np.dot(hull[i][0],np.array(pt_n)/np.linalg.norm(pt_n)))
  def mir(f):
    yield f['v'],f.get('p')
    if any(v[0]!=0 for v in f['v']) and not f.get('sym'):
      yield [(-v[0],v[1],v[2]) for v in f['v']],(-f['p'][0],f['p'][1],f['p'][2]) if f.get('p') else None
  F=[]
  for f in fins:
    for v,p in mir(f):
      ids=[idx(x) for x in v]; a,b,c=[np.array(x,float) for x in v[:3]]
      n=np.cross(b-a,c-a); n/=np.linalg.norm(n)
      for s in(1,-1): F.append((parent(p) if p else None,n*s,fix(n*s,ids),0 if s==1 else 7))
  for f in F:
    if f[0] is not None: out.append(['H',f])
  nf0=len(out)
  for n,i in hull: out.append(['N',(None,n,i,0)])
  for f in F: out.append(['V' if f[0] is not None else 'N',f])
  for f in decals:
    for v,p in mir(f):
      pi=parent(p); n=hull[pi][0]
      out.append(['V',(pi,n,fix(n,[idx(x) for x in v]),f['m'],)])
      out[-1].append(1)
  b=[]
  for A1,B1 in ((allv[:np1],sing[:ns1]),(allv[np1:],sing[ns1:])):
    b+=[len(A1)]
    for p in A1: b+=[round(p[0]*sc),round(p[1]*sc),round(p[2]*sc)]
    b+=[len(B1)]
    for s in B1: b+=[round(s[0]*sc),round(s[1]*sc)]
  off=sum(7+len(o[1][2]) for o in out[:nf0])
  b+=[len(out),off,nf0,nf0+len(hull)]
  for o in out:
    p,n,ids,m=o[1]
    cond=0xFF if o[0]=='N' else (p+nf0)|(0x40 if o[0]=='H' else 0)
    b+=[cond,m]+[round(float(x)*58) for x in n]+[len(ids)]+ids+[ids[0]]
  print(name,'verts',len(V),'faces',len(out),'hull',len(hull),'bytes',len(b))
  return cb('mdl_'+name,b)
M=''
# mat: 0 lit, 1..5 fixed shade 0..4, 6 cutout
M+=model('heron',[(14,0,62),(48,0,-34),(20,-17,-34),(20,12,-34)],[],
  fins=[dict(v=[(20,-17,-8),(28,-38,-46),(20,-17,-34)],p=(.5,-1,.3))],
  decals=[dict(v=[(8,-6.2,28),(8,-11.5,-2),(-8,-11.5,-2),(-8,-6.2,28)],p=(0,-1,.2),m=1,sym=1),
          dict(v=[(12,-8,-34),(28,-4,-34),(28,4,-34),(12,5,-34)],p=(0,0,-1),m=5)])
M+=model('shrike',[(56,0,-24)],[(0,62),(-15,-20),(11,-20),(0,-40)],
  fins=[dict(v=[(38,0,-2),(48,0,44),(56,0,-24)])],
  decals=[dict(v=[(4,-9,8),(6,-13,-8),(-6,-13,-8),(-4,-9,8)],p=(.3,-1,.2),m=1,sym=1)])
M+=model('bulwark',[(16,-10,54),(16,10,54),(34,-22,-30),(34,22,-30),(48,0,-30),(22,0,54)],[],
  fins=[dict(v=[(48,0,-30),(62,0,-52),(58,0,16),(44,0,-14)])],
  decals=[dict(v=[(10,-12.5,37),(14,-16,12),(-14,-16,12),(-10,-12.5,37)],p=(0,-1,.1),m=2,sym=1),
          dict(v=[(8,-14,-30),(30,-14,-30),(30,14,-30),(8,14,-30)],p=(0,0,-1),m=5)])
M+=model('warden',[(30,10,-40)],[(0,63),(-24,-40)],
  fins=[dict(v=[(30,10,-40),(56,2,-56),(24,8,-14)],p=(1,-.5,.3)),dict(v=[(0,-24,-40),(0,-46,-56),(0,-16,-8)])],
  decals=[dict(v=[(16,6,-40),(0,-16,-40),(-16,6,-40)],p=(0,0,-1),m=5,sym=1)])
M+=model('freighter',[(20,-14,62),(20,14,62),(26,-20,-62),(26,20,-62)],[],
  fins=[dict(v=[(0,-17,0),(0,-38,-44),(0,-19,-52)],p=(0,-1,0))],
  decals=[dict(v=[(12,-10,-62),(20,10,-62),(-20,10,-62),(-12,-10,-62)],p=(0,0,-1),m=5,sym=1),
   dict(v=[(12,-15.5,38),(13,-16.6,14),(-13,-16.6,14),(-12,-15.5,38)],p=(0,-1,0),m=1,sym=1)])
h=[(50,0),(25,-43),(25,43)]
M+=model('station',[(x,y,34) for x,y in h]+[(x,y,-34) for x,y in h],[],
  decals=[dict(v=[(28,-13,34),(28,13,34),(-28,13,34),(-28,-13,34)],p=(0,0,1),m=5,sym=1),
          dict(v=[(22,-7,34),(22,7,34),(-22,7,34),(-22,-7,34)],p=(0,0,1),m=6,sym=1)])
M+=model('crate',[(34,-34,34),(34,34,34),(34,-34,-34),(34,34,-34)],[])
M+=model('missile',[(12,8,-50)],[(0,60),(-14,-50)])
M+=model('umbral',[(26,0,0)],[(-62,0),(62,0),(0,40),(0,-26)],
  decals=[dict(v=[(8,-6,29),(8,6,29),(0,0,36)],p=(1,0,1),m=5)] and [])
open(G+'models.c','w').write(M)
# -------------- tiles ----------------
def tile(px): # 8x8 idx -> 32 bytes
  b=[]
  for r in px:
    for p in range(4):
      v=0
      for c in r: v=v*2+((int(c)>>p)&1)
      b.append(v)
  return b
base=[] # tiles 1..116
for c in (2,3,15):
  for y in range(4):
    for x in range(4):
      t=np.zeros((8,8),int); t[y,x]=c
      if c==15: t[y,(x+1)]=c if x<3 else 0; 
      base+=tile(t)
pat=[(0xFF,0),(0xAA,0x55),(0,0xFF),(0xAA,0xFF),(0xFF,0xFF)]
for g in range(4):
  for p0,p1 in pat:
    for r in range(8):
      a,b_=p0,p1
      if r&1: a=((a>>1)|(a<<7))&255; b_=((b_>>1)|(b_<<7))&255
      o=a|b_; base+=[a,b_,o if g&1 else 0,o if g&2 else 0]
# font: own 7x7 squared design, 48 glyphs : ' ' 0-9 A-Z . , - : / % + ! ( ) >
FONT={
'0':"3E 63 67 6B 73 63 3E",'1':"0C 1C 3C 0C 0C 0C 3F",'2':"7E 03 03 3E 60 60 7F",'3':"7E 03 03 1E 03 03 7E",
'4':"06 0E 1E 36 66 7F 06",'5':"7F 60 7E 03 03 63 3E",'6':"3E 60 60 7E 63 63 3E",'7':"7F 03 06 0C 18 18 18",
'8':"3E 63 63 3E 63 63 3E",'9':"3E 63 63 3F 03 03 3E",'A':"1E 33 63 63 7F 63 63",'B':"7E 63 63 7E 63 63 7E",
'C':"3F 60 60 60 60 60 3F",'D':"7C 66 63 63 63 66 7C",'E':"7F 60 60 7C 60 60 7F",'F':"7F 60 60 7C 60 60 60",
'G':"3F 60 60 67 63 63 3F",'H':"63 63 63 7F 63 63 63",'I':"3F 0C 0C 0C 0C 0C 3F",'J':"0F 03 03 03 03 63 3E",
'K':"63 66 6C 78 6C 66 63",'L':"60 60 60 60 60 60 7F",'M':"63 77 7F 6B 63 63 63",'N':"63 73 7B 6F 67 63 63",
'O':"3E 63 63 63 63 63 3E",'P':"7E 63 63 7E 60 60 60",'Q':"3E 63 63 63 6B 66 3D",'R':"7E 63 63 7E 6C 66 63",
'S':"3F 60 60 3E 03 03 7E",'T':"7F 0C 0C 0C 0C 0C 0C",'U':"63 63 63 63 63 63 3E",'V':"63 63 63 63 36 1C 08",
'W':"63 63 63 6B 7F 77 63",'X':"63 63 36 1C 36 63 63",'Y':"63 63 63 3F 03 03 7E",'Z':"7F 03 06 1C 30 60 7F",
'.':"00 00 00 00 00 18 18",',':"00 00 00 00 18 18 30",'-':"00 00 00 3E 00 00 00",':':"00 18 18 00 18 18 00",
'/':"03 06 0C 18 30 60 00",'%':"62 66 0C 18 33 63 00",'+':"00 0C 0C 3F 0C 0C 00",'!':"0C 0C 0C 0C 00 0C 0C",
'(':"0C 18 30 30 30 18 0C",')':"30 18 0C 0C 0C 18 30",'>':"30 18 0C 06 0C 18 30"}
CH=" 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.,-:/%+!()>"
assert len(CH)==48
def glyph(ch,c=15,bg=0):
  t=np.full((8,8),bg)
  if ch!=' ':
    for y,h in enumerate(FONT[ch].split()):
      for x in range(8):
        if int(h,16)>>(7-x)&1: t[y,x]=c
  return t
for ch in CH: base+=tile(glyph(ch))
assert len(base)==116*32,len(base)//32
cmap=[0]*128
for i,ch in enumerate(CH): cmap[ord(ch)]=69+i
# ---------------- dashboard 256x48 (idx: 4 navy panel,8 mid blue,12 green grid, 1-3 greys,...) -------------
W=np.full((48,256),4)
W[0:8]=0; W[0]=2; W[1]=1; W[7]=1
im=Image.fromarray(W.astype(np.uint8)); d=ImageDraw.Draw(im)
def bev(x0,y0,x1,y1,f=0):
  d.rectangle([x0,y0,x1,y1],fill=f); d.line([x0,y0,x1,y0],fill=8); d.line([x0,y0,x0,y1],fill=8); d.line([x0,y1,x1,y1],fill=2); d.line([x1,y0,x1,y1],fill=2)
d.rectangle([88,8,167,47],fill=0)
hx=[(104,10),(151,10),(166,27),(151,44),(104,44),(89,27),(104,10)]
d.line(hx,fill=12); d.line([89,27,166,27],fill=12); d.line([127,10,127,44],fill=12); d.line([128,10,128,44],fill=12)
d.line([86,8,86,47],fill=8);d.line([169,8,169,47],fill=8); d.line([87,8,87,47],fill=1);d.line([168,8,168,47],fill=1)
# compass box
bev(216,24,247,47); d.line([231,28,231,30],fill=8); d.line([232,28,232,30],fill=8);d.line([231,41,231,43],fill=8); d.line([232,41,232,43],fill=8)
W=np.array(im).astype(int)
def txt(s,x,y,c):
  for i,ch in enumerate(s):
    g=glyph(ch,c,4); W[y:y+7,x+i*8:x+i*8+8]=g[:7]
for i,s in enumerate(["FR","RR","EN","FU","HT"]): txt(s,8,8+i*8,3)
for i,s in enumerate(["SP"]): txt(s,176,8+i*8,3)
txt("CR",176,16,3); 
txt("MS",176,24,3); txt("HL",176,32,3)
def tiles_of(W,start):
  uniq={}; data=[]; mp=[]
  uniq[bytes(tile(np.zeros((8,8),int)))]=0
  for y in range(0,W.shape[0],8):
    for x in range(0,W.shape[1],8):
      k=bytes(tile(W[y:y+8,x:x+8]))
      if k not in uniq: uniq[k]=start+len(data)//32; data+=list(k)
      mp.append(uniq[k])
  return data,mp
bars=[]
for col_ in (0,1): # cool, warm
 for lv in range(9):
  t=np.full((8,8),4); t[1:7]=0
  for x in range(lv): t[1:7,x]= (10 if col_==0 else 6); 
  if lv: t[1,:lv]=(11 if col_==0 else 7); t[6,:lv]=(9 if col_==0 else 5)
  bars+=tile(t)
DASH=117
BAR=DASH; dd,dm=tiles_of(W,DASH+18)
dash=bars+dd
# green-on-panel digits not needed: font has black bg
print('dash tiles',len(dash)//32); assert len(dash)//32<=80
out='// generated\n'+cb('base_tiles',base)+cb('dash_tiles',dash)+cb('dash_map',dm)
# ---------------- misc sprites 374.. (8x16) ------------
sp=[]
def s16(a): return tile(a[:8])+tile(a[8:])
a=np.zeros((16,8),int); 
for i in range(4): a[4-i if 0 else 3+i,3-min(i,3)]=12; a[3+i,4+min(i,3)]=12
a[0:3,3]=12;a[0:3,4]=12
a[8:]=a[7::-1] if 0 else a[:8][::-1]
sp+=s16(a)
b=np.zeros((16,8),int); b[0:2,0:3]=13; sp+=s16(b)
b=np.zeros((16,8),int); b[0:2,0:3]=12; sp+=s16(b)
rng=np.random.RandomState(5)
for st_,(r0,r1) in enumerate([(0,4.5),(0,7.8),(4.5,7.9)]):
  f=np.zeros((16,16),int)
  for y in range(16):
    for x in range(16):
      r=math.hypot(x-7.5,y-7.5)+rng.rand()*2.2-1.1
      if r0<=r<r1:
        k=r/r1 if st_<2 else .55+rng.rand()*.4
        f[y,x]=15 if k<.4 else 13 if k<.7 else 14
  sp+=s16(f[:,:8])+s16(f[:,8:])
out+=cb('misc_sprites',sp)
# ---------------- logo --------------
from glob import glob
fp=[f for f in ['/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf','/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf'] if os.path.exists(f)]
def logo(s,w,hh):
  f=ImageFont.truetype(fp[-1],64); bb=f.getbbox(s); im=Image.new('L',(bb[2]-bb[0],bb[3]-bb[1])); ImageDraw.Draw(im).text((-bb[0],-bb[1]),s,font=f,fill=255)
  im=im.resize((w-4,hh-4),Image.LANCZOS); m=np.zeros((hh,w),bool); m[1:hh-3,1:w-3]=np.array(im)>120
  o=np.zeros((hh,w),int)
  sh=np.zeros_like(m); sh[2:,2:]=m[:-2,:-2]; sh2=np.zeros_like(m); sh2[1:,1:]=m[:-1,:-1]
  o[sh|sh2]=4
  B=[[0,2],[3,1]]
  for y in range(hh):
    for x in range(w):
      if m[y,x]:
        k=y/hh; horizon=.52
        ramp=[13,14,15] if k<horizon else [5,6,7]
        v=(k/horizon if k<horizon else 1-(k-horizon)/(1-horizon))*2
        o[y,x]=ramp[min(2,int(v+ (B[y&1][x&1]+.5)/4))]
  return o
L1=logo('MERIDIAN',184,32); L2=logo('DRIFT',120,32)
L=np.zeros((64,184),int); L[:32]=L1; L[32:,64:]=L2
ld,lm_=tiles_of(L,117); print('logo tiles',len(ld)//32); assert len(ld)//32<=156
open(G+'bank3data.c','w').write(cb('logo_tiles',ld)+'const unsigned int logo_map[%d]={%s};\n'%(len(lm_),','.join(map(str,lm_)))+'const unsigned char logo_n=%d;\n'%(len(ld)//32))
open(G+'gfx.c','w').write(out)
open(G+'bank4.c','w').write(cb('star_tab',st))
# ----------------- planets: 6 types, sizes 8..56 step 4, one bank each ----------
def noise(seed,oct=5):
  r=np.random.RandomState(seed); fs=[]
  for o in range(oct):
    fs.append((r.normal(size=3)*1.0,r.rand(6,3)*2-1,r.rand(6)*6.28,2.0**o*1.7))
  def n(P):
    s=0;a=1
    for _,dirs,ph,fr in fs:
      for dv,p in zip(dirs,ph): s=s+a*np.sin(P@(dv*fr*2)+p)/2.4
      a*=.6
    return s
  return n
PT=[]
sms=lambda r,g,b:r|g<<2|b<<4
PT.append(('ocean',[(0,0,1),(0,1,2),(0,1,3),(1,2,3),(0,1,0),(0,2,0),(1,2,0),(2,2,1),(1,2,2),(2,3,3),(3,3,3)]))
PT.append(('desert',[(1,0,0),(1,1,0),(2,1,0),(2,1,1),(3,2,1),(3,2,0),(3,3,1),(3,3,2),(2,2,1),(3,3,3),(1,0,0)]))
PT.append(('gas',[(1,0,0),(1,0,1),(2,1,0),(2,1,1),(3,1,1),(3,2,1),(3,2,2),(3,3,2),(2,0,0),(3,3,3),(1,1,1)]))
PT.append(('ice',[(0,0,1),(0,1,1),(0,1,2),(1,1,2),(1,2,2),(1,2,3),(2,2,3),(2,3,3),(3,3,3),(0,2,2),(1,1,1)]))
PT.append(('lava',[(1,0,0),(1,1,1),(2,0,0),(2,1,0),(3,0,0),(3,1,0),(3,2,0),(3,3,0),(3,3,2),(2,1,1),(0,0,0)]))
PT.append(('toxic',[(0,1,0),(0,1,1),(1,1,0),(1,2,0),(0,2,1),(1,3,1),(2,3,0),(2,3,1),(3,3,1),(1,0,1),(2,1,2)]))
def srgb(c): return np.array(c)/3.0
Bay=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16.0-.47
Lt=np.array([-.62,-.55,-.56]); Lt/=np.linalg.norm(Lt)
sheet=Image.new('RGB',(13*60,6*60))
for pi,(nm,pal) in enumerate(PT):
  P=np.array([srgb(c) for c in pal]); n=noise(pi*7+3); n2=noise(pi*7+4,3)
  bank=[]; offs=[]
  for si in range(13):
    s=8+si*4; cw=math.ceil(s/8); rh=math.ceil(s/16); img=np.zeros((rh*16,cw*8),int)
    N=8 if s<24 else 5
    g=(np.arange(s*N)+.5)/(s*N)*2-1; X,Y=np.meshgrid(g,g); R=X*X+Y*Y; Z=-np.sqrt(np.clip(1-R,0,1)); Q=np.stack([X,Y,Z],-1)
    ca=.45; T=np.stack([X*math.cos(ca)-Y*math.sin(ca),X*math.sin(ca)+Y*math.cos(ca),Z],-1)
    f=n(T*1.0); f2=n2(T)
    def mix(a,b,t): t=np.clip(t,0,1)[...,None]; return a*(1-t)+b*t
    c=lambda *v:np.array(v)/3.0
    if nm=='ocean':
      C=np.where((f>.25)[...,None],mix(c(.3,1.8,.3),c(2.2,2.1,.9),(f-.4)*1.2),mix(c(0,.6,2.0),c(.5,1.6,3),(f+1)*.8))
      C=mix(C,c(3,3,3),(f2*1.1+np.sin(T[...,1]*9+f)*.5-.45)*1.6); C=mix(C,c(3,3,3),(abs(T[...,1])-.84)*9)
    elif nm=='desert': C=mix(c(1.7,.8,.2),c(3,2.4,1.1),f*.45+.5); C=mix(C,c(1,.4,0),(f2-.5)*2)
    elif nm=='gas':
      bnd=np.sin(T[...,1]*13+f*.7)+.5*np.sin(T[...,1]*29+f2); C=mix(c(2.2,.9,.6),c(3,2.6,1.9),bnd*.4+.5)
      e=((T[...,0]+.25)/.3)**2+((T[...,1]-.33)/.15)**2; C=mix(C,c(2.2,.1,0),(1.1-e)*2)
    elif nm=='ice': C=mix(c(.9,1.7,2.7),c(3,3,3),f*.5+.6); C=mix(C,c(0,1.2,2),(1-abs(f2)*9))
    elif nm=='lava':
      C=mix(c(.8,.5,.5),c(1.4,.9,.8),f*.5+.5)
    else: C=mix(c(.7,1.6,0),c(2.4,3,.8),np.sin(T[...,1]*7+f*2)*.5+.5); C=mix(C,c(1.6,.6,1.6),(f2-.6)*2)
    lit=np.clip((Q@Lt),0,1)**.8; lit=lit*1.18+.02
    C=C*lit[...,None]
    if nm=='lava': cr=np.clip(1-abs(f)*5,0,1)[...,None]; C=C*(1-cr)+cr*c(3,1.6,.1)*(.45+.55*np.clip(lit,0,1))[...,None]
    rimc={'ocean':(1,2,3),'ice':(2,3,3),'gas':(3,2,1.4),'desert':(3,2,1),'lava':(2,.4,0),'toxic':(2,3,1)}[nm]
    rim=np.clip((R-.80)*5,0,1)*np.clip(lit*1.3,0,1); C=C+rim[...,None]*np.array(rimc)/3*.45
    C=np.clip(C,0,1); C[R>1]=0
    cov=(R<=1).astype(float).reshape(s,N,s,N).mean((1,3))
    C=C.reshape(s,N,s,N,3).mean((1,3))/np.maximum(cov,.01)[...,None]
    ox=(cw*8-s)//2; oy=0
    for y in range(s):
      for x in range(s):
        if cov[y,x]<.5: continue
        v=C[y,x]+Bay[y&3,x&3]*.22
        w=np.array([1,1.3,.8]); dst=(((P-v)*w)**2).sum(1); 
        # dark side goes to 'black' = darkest idx
        img[y+oy,x+ox]=1+int(np.argmin(dst))
    offs.append(len(bank))
    for cx in range(cw):
      for ry in range(rh):
        bank+=s16(img[ry*16:ry*16+16,cx*8:cx*8+8])
    pim=Image.fromarray(np.uint8(np.concatenate([[[0,0,0]],P*255])[img])); sheet.paste(pim,(si*60,pi*60))
  assert len(bank)<16000
  open(G+'bank%d.c'%(6+pi),'w').write('const unsigned int pl_off%d[13]={%s};\n'%(pi,','.join(map(str,offs)))+cb('pl_dat%d'%pi,bank))
sheet.resize((13*120,720),0).save('shots/planets.png')
open(G+'planpal.c','w').write(cb('cmap',cmap)+cb('planet_pal_',[sms(*c) for nm,p in PT for c in p]))
