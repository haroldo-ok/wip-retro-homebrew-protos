import sys;sys.path.insert(0,'tools')
from palettes import PAL
from PIL import Image,ImageDraw
import math
FONT="0000000000 00005F0000 0007000700 147F147F14 242A7F2A12 2313086462 3649552250 0005030000 001C224100 0041221C00 14083E0814 08083E0808 0050300000 0808080808 0060600000 2010080402 3E5149453E 00427F4000 4261514946 2141454B31 1814127F10 2745454539 3C4A494930 0171090503 3649494936 064949291E 0036360000 0056360000 0814224100 1414141414 0041221408 0201510906 324979413E 7E1111117E 7F49494936 3E41414122 7F4141221C 7F49494941 7F09090901 3E4149497A 7F0808087F 00417F4100 2040413F01 7F08142241 7F40404040 7F020C027F 7F0408107F 3E4141413E 7F09090906 3E4151215E 7F09192946 4649494931 01017F0101 3F4040403F 1F2040201F 7F2018207F 6314081463 0708700807 6151494543".split()
def planar(px):
    o=[]
    for y in range(8):
        b=[0]*4
        for x in range(8):
            for p in range(4):
                if px[y][x]>>p&1:b[p]|=128>>x
        o+=b
    return o
def tiles(im,tall=False):
    w,h=im.size;P=im.load();o=[];t=lambda x,y:planar([[P[x+i,y+j] for i in range(8)] for j in range(8)])
    if tall:
        for y in range(0,h,16):
            for x in range(0,w,8):o+=t(x,y)+t(x,y+8)
    else:
        for y in range(0,h,8):
            for x in range(0,w,8):o+=t(x,y)
    return o
font=[]
for g in FONT:
    c=[int(g[i:i+2],16) for i in range(0,10,2)]
    b=[0]*8
    for i in range(5): b[i+1]|=c[i]; b[i+2]|=c[i]
    font+=planar([[ 1 if (b[x]>>y&1) else 0 for x in range(8)] for y in range(8)])
def icon(k):
    im=Image.new('P',(32,32),0);d=ImageDraw.Draw(im)
    col=[5,5,4,3,6][k]
    d.rectangle((0,0,31,31),fill=7);d.rectangle((1,1,30,30),fill=1);d.rectangle((2,2,29,29),fill=6)
    d.rectangle((2,27,29,29),fill=4)
    if k<2:
        p=[(5,14),(16,4),(16,10),(26,10),(26,18),(16,18),(16,24)]
        if k==1:p=[(31-x,y) for x,y in p]
        d.polygon(p,fill=1)
    elif k==2: d.polygon([(12,4),(19,4),(19,11),(25,11),(16,20),(15,20),(6,11),(12,11)],fill=1);d.rectangle((7,22,24,24),fill=1)
    elif k==3:
        for y in (5,14): d.polygon([(15,y),(16,y),(26,y+8),(20,y+8),(16,y+5),(15,y+5),(11,y+8),(5,y+8)],fill=1)
    else:
        for a in range(8):
            t=a*math.pi/4;d.line((15.5+7*math.cos(t),14+7*math.sin(t),15.5+10*math.cos(t),14+10*math.sin(t)),fill=2,width=1)
        d.ellipse((10,8,21,19),fill=2);d.ellipse((13,11,18,16),fill=1)
    return tiles(im,True)
misc=Image.new('P',(8*8,16),0);d=ImageDraw.Draw(misc)
# car icon (2 tiles), bar empty, bar full, marker, rule top, rule bottom ; rain in col 7 (tall)
d.rectangle((5,0,9,1),fill=2);d.polygon([(4,2),(10,2),(12,4),(2,4)],fill=5);d.rectangle((1,4,14,6),fill=3);d.rectangle((2,6,4,7),fill=7);d.rectangle((11,6,13,7),fill=7)
d.rectangle((16,3,23,4),fill=7);d.rectangle((24,3,31,4),fill=1);d.rectangle((32,3,39,4),fill=4)
d.line((40,7,47,7),fill=7);d.line((48,0,55,0),fill=7)
mt=tiles(misc.crop((0,0,56,8)))
r=Image.new('P',(8,16),0);ImageDraw.Draw(r).line((5,1,2,14),fill=8);rain=tiles(r,True)
SP=[(0,0,0),(3,3,2),(3,2,0),(2,1,0),(2,0,0),(0,1,1),(0,0,1),(1,1,1),(1,2,2),(0,3,1)]+[(0,0,0)]*6
c=open('gen/assets.c','w');h=open('gen/assets.h','w')
def arr(n,d):
    c.write(f'const unsigned char {n}[]={{'+','.join(map(str,d))+'};\n');h.write(f'extern const unsigned char {n}[];\n#define {n}_size {len(d)}\n')
arr('font_t',font);arr('icons_t',sum((icon(k) for k in range(5)),[]));arr('misc_t',mt);arr('rain_t',rain)
arr('spr_pal',[r|(g<<2)|(b<<4) for r,g,b in SP]);arr('bg_pals',sum(PAL,[]))
# script
st=[];ev=[];wr=[];fk=[];o=['typedef struct{unsigned char kind,in1,in2,fall;unsigned int open,dead,fs,fe,cp,as,ae,re;}ev_t;','typedef struct{unsigned int start,end;unsigned char first,n;unsigned int hit,fall,dz,dz1;}st_t;','typedef struct{unsigned int st,en,l,r;}fork_t;']
for l in open('gen/meta.txt'):
    w=l.split()
    if w[0]=='title':o.append(f'#define TITLE0 {w[1]}\n#define TITLE1 {w[2]}')
    if w[0]=='film':o.append(f'#define {w[1]}0 {w[2]}\n#define {w[1]}1 {w[3]}')
    if w[0]=='stage':st.append([w[2],w[3],len(ev),0])
    if w[0]=='wreck':wr.append(w[1:])
    if w[0]=='event':ev.append([w[1],w[2],w[3],w[12]]+w[4:12]);st[-1][3]+=1
    if w[0]=='fork':fk.append(w[1:])
    if w[0]=='sub':
        t=l.rstrip('\n').split(' ',2)[2];assert all(len(x)<=31 for x in t.split('|')),t
o.append('static const ev_t evs[]={'+','.join('{'+','.join(e)+'}' for e in ev)+'};');o.append('static const st_t sts[]={'+','.join('{%s,%s,%d,%d,'%tuple(s)+','.join(w)+'}' for s,w in zip(st,wr))+'};')
o.append('static const fork_t forks[]={'+','.join('{'+','.join(f)+'}' for f in fk)+'};\n')
open('gen/script.h','w').write('\n'.join(o))
