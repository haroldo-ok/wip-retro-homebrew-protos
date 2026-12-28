#!/usr/bin/env python3
"""Generates every asset of Viaduct Zero (art, maps, waves, music, sfx) -> src/gfx.c src/bank2.c src/data.h"""
import random, math, sys, os
from PIL import Image, ImageDraw
random.seed(7)
G=[];B=[];A=[];H=['#ifndef DATA_H','#define DATA_H']
def emit(L,name,data,t='unsigned char'):
    H.append(f'extern const {t} {name}[{len(data)}];')
    L.append(f'const {t} {name}[{len(data)}]={{'+','.join(map(str,data))+'};')
    return len(data)
def define(n,v): H.append(f'#define {n} {v}')
def tilebytes(px):            # px: 8 rows of 8 indices
    o=[]
    for r in px:
        for p in range(4): o.append(sum(((r[x]>>p)&1)<<(7-x) for x in range(8)))
    return o
def cut(im,x,y): return [[im[y+j][x+i] for i in range(8)] for j in range(8)]
def rgb(r,g,b): return r|(g<<2)|(b<<4)
# ------------------------------------------------------------------ palettes
SPR=[(0,0,1),(0,0,0),(1,1,1),(2,2,2),(3,3,3),(0,1,2),(0,2,3),(1,3,3),(1,0,0),(3,0,0),(3,1,0),(3,3,0),(1,0,1),(3,0,2),(1,3,1),(0,0,1)]
# bg: 0 unused/black,1 outline,2 deck,3 deck light,4 edge light,5 lane,6 hazard | 7-10 far | 11-13 mid | 14 deck dark 15 white
PAL=[
 [(0,0,0),(0,0,0),(1,1,1),(2,2,2),(3,3,3),(3,3,1),(3,1,0), (0,0,1),(0,1,1),(0,1,2),(2,1,0), (1,0,1),(2,0,2),(3,2,1), (0,0,0),(3,3,3)],
 [(0,0,0),(0,0,0),(2,2,2),(3,3,2),(3,3,3),(3,3,3),(0,1,2), (1,0,0),(2,1,0),(2,1,1),(3,2,1), (1,1,0),(0,2,2),(1,3,3), (1,1,1),(3,3,3)],
 [(0,0,0),(0,0,0),(1,1,2),(2,2,3),(3,3,3),(3,2,0),(3,0,0), (0,0,1),(0,1,2),(0,2,2),(1,3,3), (0,1,0),(1,2,1),(2,3,1), (1,1,1),(3,3,3)],
 [(0,0,0),(0,0,0),(0,1,1),(1,2,2),(2,3,3),(3,3,0),(3,3,0), (1,0,0),(1,0,0),(2,0,0),(3,1,0), (1,0,1),(2,2,2),(3,2,0), (0,0,1),(3,3,3)]]
emit(G,'pal_bg',[rgb(*c) for p in PAL for c in p]); emit(G,'pal_spr',[rgb(*c) for c in SPR])
# ------------------------------------------------------------------ parallax layers (32x32 far, 16x32 mid, mirrored at run time)
class C:
    def __init__(s,w,h,f=0): s.w,s.h=w,h; s.p=[[f]*w for _ in range(h)]
    def px(s,x,y,c):
        if 0<=x<s.w: s.p[y%s.h][x]=c
    def box(s,x,y,w,h,c):
        for j in range(h):
            for i in range(w): s.px(x+i,y+j,c)
def far(t):
    c=C(32,32,7)
    if t==0:                                  # night city: streets (lit) and rooftops
        for y in range(32): c.px(31,y,8); c.px(30,y,8)
        for x in range(32): c.px(x,15,8); c.px(x,14,8)
        for y in (3,11,22,27): c.px(31,y,10)
        for x in (5,17,24): c.px(x,15,10)
        for (x,y,w,h) in [(1,17,12,8),(15,17,13,13),(2,27,10,5),(1,2,8,11),(11,1,8,6),(11,9,8,4),(21,1,8,12)]:
            c.box(x+1,y+1,w,h,0); c.box(x,y,w,h,8); 
            for i in range(w): c.px(x+i,y,9)
            for j in range(h): c.px(x,y+j,9)
            for j in range(3,h-1,3):
                for i in range(2,w-1,3):
                    q=random.random()
                    c.px(x+i,y+j,10 if q<.45 else 7)
            if w*h>90: c.box(x+w-5,y+h-5,3,3,9); c.px(x+w-4,y+h-4,7)
    elif t==1:                                # canyon floor: strata, boulders
        for y in range(32):
            for x in range(32):
                v=math.sin(2*math.pi*(y/32)+x*.28+1.2*math.sin(2*math.pi*y/16+x*.1))+.35*math.sin(2*math.pi*y/8+x*.7)
                c.px(x,y,7 if v<-.65 else 8 if v<.35 else 9 if v<.95 else 10)
        for (x,y,r) in [(6,8,3),(22,20,4),(14,27,2),(27,5,2)]:
            for j in range(-r,r+1):
                for i in range(-r,r+1):
                    if i*i+j*j<=r*r: c.px(x+i+1,y+j+1,7)
            for j in range(-r,r+1):
                for i in range(-r,r+1):
                    if i*i+j*j<=r*r: c.px(x+i,y+j,10 if i+j<-r*.4 else 9)
    elif t==2:                                # sea: swell and crests
        for y in range(32):
            for x in range(32):
                v=math.sin(2*math.pi*(2*y/32)+1.5*math.sin(x*.2*2*math.pi/6.4*1.0+2*math.pi*y/32))
                c.px(x,y,8 if v>.1 else 7)
                if v>.93: c.px(x,y,9)
        for (x,y,l) in [(3,4,6),(18,10,8),(8,19,7),(23,26,6),(13,29,4)]:
            for i in range(l): c.px(x+i,y+(abs(i-l//2)>l//4),10); c.px(x+i,y+1+(abs(i-l//2)>l//4),9)
    else:                                     # foundry: plates split by molten cracks
        pts=[(5,5),(20,3),(28,14),(12,15),(3,24),(18,25),(29,28)]
        for y in range(32):
            for x in range(32):
                d=sorted(math.hypot(x-a,min(abs(y-b),32-abs(y-b))) for a,b in pts)
                e=d[1]-d[0]; c.px(x,y,10 if e<.9 else 9 if e<2.1 else 0 if e<3 else 7)
        for (a,b) in pts: c.box(a-1,b-1,3,2,0)
    return c
def mid(t):
    c=C(16,32,11)
    if t==0:                                  # lower freeway
        for y in range(32):
            c.px(0,y,0); c.px(1,y,12); c.px(2,y,0)
            if y%16<7: c.px(9,y,13)
            c.px(15,y,12)
        c.box(4,5,4,7,0); c.box(4,4,4,6,12); c.px(4,10,13);c.px(7,10,13); c.box(5,6,2,2,0)
        c.box(11,21,3,7,0); c.box(11,20,3,6,13); c.box(12,22,1,2,0)
    elif t==1:                                # river
        for y in range(32):
            w=int(2.5+1.5*math.sin(2*math.pi*y/32))
            for x in range(16): c.px(x,y,11 if x<w else 13 if x==w else 12)
        for (x,y,l) in [(7,3,5),(10,12,5),(6,20,6),(11,28,4)]:
            for i in range(l): c.px(x+i,y,13)
    elif t==2:                                # pipeline
        for y in range(32):
            for x in range(16): c.px(x,y,[0,11,11,12,12,13,12,12,11,11,0,0,11,12,13,12][x])
        c.box(0,6,11,4,12); c.box(0,6,11,1,13); c.box(0,10,11,1,0); c.box(11,20,5,3,12); c.box(11,20,5,1,13); c.box(11,23,5,1,0)
    else:                                     # conveyor with ingots
        for y in range(32):
            c.px(0,y,0); c.px(1,y,12); c.px(2,y,12); c.px(3,y,0)
            if y%8==0:
                for x in range(4,16): c.px(x,y,0)
        c.box(8,9,8,14,0); c.box(8,8,8,13,13); c.box(9,9,7,2,15)
        for y in (3,19): c.px(1,y,13); c.px(2,y,13)
    return c
def column_major(c):          # columns of 8px, each stored top to bottom, so a vertical shift is a pointer offset
    o=[]
    for x in range(0,c.w,8):
        for y in range(0,c.h,8): o+=tilebytes(cut(c.p,x,y))
    return o
emit(A,'far_gfx',sum((column_major(far(t)) for t in range(4)),[]))
emit(A,'mid_gfx',sum((column_major(mid(t)) for t in range(4)),[]))
# ------------------------------------------------------------------ deck tiles
def fill(v):
    c=C(8,8,2)
    if v==1:
        for x,y in((2,1),(5,4),(1,6)): c.px(x,y,3)
    if v==2:
        for x,y in((6,2),(3,5)): c.px(x,y,14)
    if v==3:                                  # lane dash
        c.box(3,0,2,8,5)
    if v==4:                                  # grate
        c.box(0,0,8,8,1)
        for y in (1,3,5): c.box(1,y,6,1,3)
        c.box(0,7,8,1,3)
    if v==5:                                  # crack
        for x,y in((0,2),(1,2),(2,3),(3,3),(3,4),(4,5),(5,5),(6,6),(6,7),(5,2),(4,3)): c.px(x,y,1)
        c.px(2,2,3);c.px(4,4,3)
    if v==6:                                  # chevron
        for i in range(4): c.box(i,3+i-3+0 if 0 else 6-i,2,2,5); c.box(6-i,6-i,2,2,5)
    if v==7:                                  # expansion joint
        c.box(0,3,8,1,1); c.box(0,4,8,1,3)
    return c
deck=[]
for m in range(16):           # bit0 L void, 1 R void, 2 U void, 3 D void
    c=fill(1 if m in(1,2,4,8) else 0)
    if m&1: c.box(0,0,1,8,1); c.box(1,0,2,8,4); c.box(3,0,1,8,14)
    if m&2: c.box(7,0,1,8,1); c.box(5,0,2,8,4); c.box(4,0,1,8,14)
    if m&4:                                   # road ends ahead: warning stripes
        c.box(0,0,8,1,1); c.box(0,1,8,1,4)
        for x in range(8):
            for y in range(2,7): c.px(x,y,6 if (x+y)%8<4 else 1)
        c.box(0,7,8,1,14)
    if m&8: c.box(0,5,8,1,4); c.box(0,6,8,1,14); c.box(0,7,8,1,1)
    deck.append(c)
for v in range(1,8): deck.append(fill(v))
DECK=40
FAR,MID=16,32
define('FAR_T',FAR);define('MID_T',MID);define('DECK_T',DECK)
emit(A,'deck_gfx',sum((tilebytes(c.p) for c in deck),[]))
F0=DECK+15
# ------------------------------------------------------------------ font (+ panel) – sprite palette
font={'+':'08083E0808','<':'0814224100','>':'0041221408',"'":'0005030000','?':'0201510906','!':'00005F0000',',':'0050300000','-':'0808080808','.':'0060600000','/':'2010080402','0':'3E5149453E','1':'00427F4000','2':'4261514946','3':'2141454B31','4':'1814127F10','5':'2745454539','6':'3C4A494930','7':'0171090503','8':'3649494936','9':'064949291E',':':'0036360000',
'A':'7E1111117E','B':'7F49494936','C':'3E41414122','D':'7F4141221C','E':'7F49494941','F':'7F09090901','G':'3E4149497A','H':'7F0808087F','I':'00417F4100','J':'2040413F01','K':'7F08142241','L':'7F40404040','M':'7F020C027F','N':'7F0408107F','O':'3E4141413E','P':'7F09090906','Q':'3E4151215E','R':'7F09192946','S':'4649494931','T':'01017F0101','U':'3F4040403F','V':'1F2040201F','W':'3F4038403F','X':'6314081463','Y':'0708700807','Z':'6151494543'}
def glyph(ch):
    h=font.get(ch); return [[(int(h[2*x:2*x+2],16)>>y)&1 for x in range(5)] for y in range(7)] if h else [[0]*5]*7
def ft(ch):
    c=C(8,8,15); g=glyph(ch)
    for y in range(7):
        for x in range(5):
            if g[y][x] and y<7: c.p[min(y+1,7)][x+2]=1
    for y in range(7):
        for x in range(5):
            if g[y][x]: c.px(x+1,y,4 if y<3 else 7 if y<5 else 6)
    return c
FONT=64
fg=sum((tilebytes(ft(chr(i)).p) for i in range(32,91)),[]); define('FONT_T',FONT); emit(A,'font_gfx',fg)
PANEL=FONT+59; pn=[]
def P(name,c): define(name,PANEL+len(pn)); pn.append(c)
c=C(8,8,15); c.box(0,0,1,8,1); c.box(1,0,2,8,3); c.box(3,0,1,8,2); c.box(4,0,1,8,1); c.box(1,3,2,1,4); P('T_EDGE',c)
c=C(8,8,15); c.box(0,3,8,1,5); c.box(0,4,8,1,1); P('T_RULE',c)
def bar(n,col,hi):
    c=C(8,8,1); c.box(0,0,8,1,2); c.box(0,7,8,1,15)
    c.box(0,2,n,4,col); c.box(0,2,n,1,hi); return c
define('T_LIFT',PANEL+len(pn))
for n in range(9): pn.append(bar(n,6,4))
define('T_CORE',PANEL+len(pn))
for n in range(9): pn.append(bar(n,9,11))
c=bar(7,14,4); P('T_SH1',c); c=bar(7,8,8); P('T_SH0',c)
def ic(rows): 
    c=C(8,8,15); k={'.':15,'#':1,'w':4,'c':6,'b':5,'y':11,'o':10,'R':9,'m':3}
    for y,r in enumerate(rows):
        for x,q in enumerate(r): c.p[y][x]=k[q]
    return c
P('T_RIG',ic(['...w....','...c....','..wcb...','m.ccb.m.','mwcwbbm.','mccwbbm.','m.ccb.m.','o..o..o.']))
P('T_BOMB',ic(['...m....','..mm....','..RRR...','.RwRRR..','.RwRRR..','.RRRRR..','..RRR...','........']))
P('T_GUN',ic(['..y.....','.ywy....','.ywy....','.ywy....','.yyy....','..o.....','..o.....','........']))
P('T_NIL',ic(['........','........','........','...b....','........','........','........','........']))
P('T_SPD',bar(0,11,4))
for n in range(1,9): pn.append(bar(n,11,4))
emit(A,'panel_gfx',sum((tilebytes(c.p) for c in pn),[])); assert PANEL+len(pn)<=256
HAZ=PANEL+len(pn); hz=[]
def Hz(name,cs): define(name,HAZ+len(hz)); hz.extend(cs)
def quad(f):                                  # 16x16 picture -> 4 tiles
    b=C(16,16,2)
    for y in range(16):
        for x in range(16):
            v=f(x,y)
            if v is not None: b.p[y][x]=v
    o=[]
    for y in(0,8):
        for x in(0,8): t=C(8,8,2); t.p=cut(b.p,x,y); o.append(t)
    return o
def oil(x,y):
    a=math.atan2(y-7.5,x-7.5); r=math.hypot(x-7.5,(y-7.5)*1.15); R_=6.6+1.1*math.sin(3*a+1)+.6*math.sin(5*a)
    if r>R_: return None
    if r>R_-1: return 1
    if (x-5)**2+(y-5)**2<3: return 15
    return 14 if (x+y)%7==0 or r>R_-2 else 1
Hz('H_OIL',quad(oil))
def barr(k):
    c=C(8,8,2)
    for y in range(1,7):
        for x in range(8): c.px(x,y,6 if (x+y)%8<4 else 15)
    c.box(0,0,8,1,4); c.box(0,6,8,1,14); c.box(0,7,8,1,1)
    if k==0: c.box(0,0,1,8,1)
    if k==2: c.box(7,0,1,8,1)
    return c
Hz('H_BAR',[barr(0),barr(1),barr(2)])
def ramp(k):
    c=C(8,8,3)
    for y in range(8):
        for x in range(8):
            v=(y+abs(x-3.5)-.5+8)%8
            c.px(x,y,6 if v<3 else 4 if v<4 else 3)
    if k: c.box(0,0,8,2,4); c.box(0,2,8,1,1)
    return c
Hz('H_RAMP',[ramp(0),ramp(1)])
def crumb(k):
    c=C(8,8,2)
    for x,y in([(0,3),(1,3),(2,2),(3,2),(3,1),(4,0),(3,4),(4,5),(5,5),(6,6),(7,6),(4,6),(3,7)] if k else [(1,0),(1,1),(2,2),(2,3),(3,4),(4,4),(5,3),(6,3),(7,2),(3,5),(2,6),(2,7),(6,4),(6,5),(7,6)]):
        c.px(x,y,1); c.px(x+1 if x<7 else x,y,14)
    c.box(5 if k else 0,1 if k else 5,2,1,3); c.px(0 if k else 5,7 if k else 0,6)
    return c
Hz('H_CRU',[crumb(0),crumb(1)])
define('HAZ_END',HAZ+len(hz))
def wall(k):
    c=C(8,8,14)
    c.box(0,0,8,1,1); c.box(0 if k else 4,0,1,8,1); c.box(1,1,2,1,2)
    if k: c.box(3,3,3,3,1); c.box(4,4,1,1,5)
    return c
Hz('H_WALL',[wall(0),wall(1)])
define('HAZ_T',HAZ); emit(A,'haz_gfx',sum((tilebytes(c.p) for c in hz),[])); assert HAZ+len(hz)<=256
OIL,BAR,RAMP,CRU=HAZ,HAZ+4,HAZ+7,HAZ+9
# ------------------------------------------------------------------ sprites (8x16 pairs)
K={'.':0,'#':1,'d':2,'m':3,'w':4,'b':5,'c':6,'l':7,'r':8,'R':9,'o':10,'y':11,'p':12,'k':13,'g':14,'n':15}
def half(rows,h):
    o=[]
    for r in rows: r=(r+'........')[:8]; o.append([K[q] for q in r+r[::-1]])
    while len(o)<h: o.append([0]*16)
    return o
spr=[]
def addspr(name,im):
    define(name,len(spr))
    for y in range(0,len(im),16):
        for x in range(0,len(im[0]),8): spr.append(tilebytes(cut(im,x,y))); spr.append(tilebytes(cut(im,x,y+8)))
rig=""".......#
......#w
......#w
.....#wc
.....#cl
....#wcl
.#..#cnl
#w#.#cnb
#w#.#cnn
#mm##cnn
#ymm#cbn
#ymmwccw
#mmd#wcc
#mmdmwcc
#mddmm#w
#wdd#m#c
#mdd#mmc
#oddddmm
#odd#ddm
#mdd#d##
#ddd#d#y
.#d#.###""".split('\n')
fl=[['.oo.....','.yo.....','.oo..oo.','..o...o.'],['.yy...o.','.wy..oy.','.yy...o.','.oo.....','..o.....']]
def lean(im,s):
    o=[]
    for y,r in enumerate(im):
        k=2 if y<7 else 1 if y<15 else 0
        o.append(([0]*k+r)[:16] if s>0 else (r+[0]*k)[k:k+16])
    return o
addspr('S_RIG0',half(rig+fl[0],32)); addspr('S_RIG1',half(rig+fl[1],32))
addspr('S_RIGL',lean(half(rig+fl[0],32),-1)); addspr('S_RIGR',lean(half(rig+fl[0],32),1))
dr1="""....####
..##kkkk
.#kkpppp
.#kp####
#kp#rRRR
#kp#Rooo
#p#rRoyy
#p#rRoyw""".split('\n')
def rot(im):  return [list(r) for r in zip(*im[::-1])]
d1=half(dr1+dr1[::-1],16)
d2=[r[:] for r in d1]
for i in range(16):
    for j in range(16):
        if d1[i][j]==13 and (i+j)%5<2: d2[i][j]=4
        if d1[i][j]==13 and (i-j)%5==1: d1[i][j]=7
addspr('S_DRONE',d1); addspr('S_DRONE1',d2)
trike="""..#..###
.#d##dmm
.#d#dmkk
.#d#mkkk
.###mkpp
..#mkkp#
..#mkkp#
..#mkkkp
.##mmkkk
#dd#mkkw
#md##mkw
#md#d#kk
#dd#dd#k
#dd#yd#k
.##.#w##
.....##.""".split('\n')
addspr('S_TRIKE',half(trike,16))
haul="""..######
.#dddddd
.#dmmmmm
##oooooo
#dooyyyy
#dooy###
##ooy#rr
.#ooy###
.#ooyyyy
##oooooo
#dormmmm
#dormddd
##ormmmm
.#oooooo
.#ooyyyy
.#ooy###
##ooy#rr
#dooy###
#dooyyyy
##oooooo
.#dddddd
..#dm###
.##dmmmm
#dd#mmmm
#dd#mbbb
#dd#mbll
.##dmbll
.#mdmmmm
.#ymdddd
.#wymmmm
..#####R
......##""".split('\n')
addspr('S_HAUL',half(haul,32))
tur="""...#####
..#mmmmm
.#mddddd
#mdd####
#md#mmww
#md#mrRR
#md#rRoo
#md#rRow
#md#rRow
#md#rRoo
#md#mrRR
#mdd##mm
.#mdd#dm
..#mm#dm
...###dm
.....###""".split('\n')
addspr('S_TUR',half(tur,16))
sw1="""........
#.......
##....##
#l#..#gg
#gl##ggg
.#gllgyy
.#gglgy#
..#gglgy
..##gggg
....#ggg
....#bgg
.....#bg
.....#b#
......#o
.......#
........""".split('\n')
sw2="""........
........
......##
.....#gg
....#ggg
...#lgyy
..#llgy#
.#lgglgy
#lgg#ggg
#gg##ggg
#g#.#bgg
##...#bg
#....#b#
......#y
......#o
.......#""".split('\n')
addspr('S_SWOOP',half(sw1,16)); addspr('S_SWOOP1',half(sw2,16))
define('S_EXPL',len(spr))
for f,(r,cols) in enumerate([(4,(4,11,10)),(6.5,(4,11,10)),(8,(11,10,9)),(8.3,(10,8,2))]):
    im=[[0]*16 for _ in range(16)]
    for y in range(16):
        for x in range(16):
            a=math.atan2(y-7.5,x-7.5); d=math.hypot(x-7.5,y-7.5); R=r*(1+.13*math.sin(a*5+f)+.1*math.sin(a*3+2*f)); 
            if d<R:
                q=d/R; im[y][x]=cols[0] if q<.45 else cols[1] if q<.72 else cols[2]
            if f==2 and d<3.2: im[y][x]=0
            if f==3 and (d<6 or math.sin(a*7)>.35): im[y][x]=0
    addspr(f'S_X{f}',im)
define('S_ITEM',len(spr))
def badge(ch,a,b):
    im=[[0]*16 for _ in range(16)]
    for y in range(16):
        for x in range(16):
            d=abs(x-7.5)**3+abs(y-7.5)**3
            if d<7.9**3: im[y][x]=1
            if d<6.9**3: im[y][x]=b if x+y<15 else a
            if d<5.6**3: im[y][x]=15
    g_=glyph(ch)
    for y in range(7):
        for x in range(5):
            if g_[y][x]: im[y+4][x+5]=4
    for y in range(7):
        for x in range(5):
            if g_[y][x] and im[y+4][x+6]==15: im[y+4][x+6]=b
    return im
for i,(ch,a,b) in enumerate([('P',10,11),('H',14,7),('X',5,6),('R',12,13),('S',5,7),('B',8,9),('L',12,13)]): addspr(f'S_I{i}',badge(ch,a,b))
cr_=[[0]*16 for _ in range(16)]
for y in range(1,15):
    for x in range(1,15):
        e=x in(1,14) or y in(1,14)
        cr_[y][x]=1 if e else 11 if y in(2,3) else 10 if x in(2,13) or abs(x-y)<2 or abs(x+y-15)<2 else 8 if (x+y)%2 else 10
addspr('S_CRATE',cr_)
def one(rows): return [[K[q] for q in (r+'........')[:8]] for r in rows]+[[0]*8]*(16-len(rows))
addspr('S_SHOT',one(['...w....','..ywy...','..ywy...','..ywy...','..ywy...','..yyy...','..oyo...','..oyo...','...o....','...o....']))
addspr('S_SPREAD',one(['...l....','..lwl...','..lwl...','..clc...','...c....']))
addspr('S_EB0',one(['..RRR...','.RkwkR..','.RwwwR..','.RkwkR..','..RRR...']))
addspr('S_EB1',one(['..kkk...','.kwwwk..','.kwRwk..','.kwwwk..','..kkk...']))
r0=half(rig,32)
for nm,k in(('S_FALL0',2),('S_FALL1',4)):
    im=[[0]*16 for _ in range(16)]
    for y in range(24//k):
        for x in range(16//k):
            q=[r0[y*k+j][x*k+i] for j in range(k) for i in range(k)]; q=[v for v in q if v]
            if len(q)*2>=k*k: im[y+8-12//k][x+8-8//k]=max(set(q),key=lambda v:(q.count(v),v))
    addspr(nm,im)
addspr('S_SEEK',one(['...l....','..lgl...','..lgl...','..ggg...','.gg.gg..','..y.y...','...o....']))
addspr('S_LANCE',one(['...w....','...l....','..lwl...','..cwc...','..cwc...','..cwc...','..cwc...','..cwc...','..cwc...','..bcb...','..bcb...','...b....','...b....']))
addspr('S_REAR',one(['...o....','..oyo...','..yyy...','..ywy...','..ywy...','..ywy...','...w....']))
addspr('S_WARN',one(['..###...','.#yyy#..','.#yyy#..','.#yyy#..','.#yRy#..','.##R##..','..#y#...','..###...','.#yyy#..','.#yyy#..','..###...']))
sh_=[[0]*16 for _ in range(16)]
for y in range(16):
    for x in range(16):
        if ((x-7.5)/6.5)**2+((y-7.5)/7)**2<1 and (x+y)%2==0: sh_[y][x]=1
addspr('S_SHAD',sh_)
def art(fn,h=16):                             # left half drawn with shapes, mirrored, outlined
    im=Image.new('L',(16,h),0); d=ImageDraw.Draw(im)
    fn(lambda p,c: d.polygon(p,fill=c),lambda x,y,w,hh,c: d.rectangle((x,y,x+w-1,y+hh-1),fill=c),lambda b,c: d.ellipse(b,fill=c))
    p=[[im.getpixel((x if x<8 else 15-x,y)) for x in range(16)] for y in range(h)]; o=[r[:] for r in p]
    for y in range(h):
        for x in range(16):
            if p[y][x] and any(not(0<=x+a<16 and 0<=y+b<h) or p[y+b][x+a]==0 for a,b in((1,0),(-1,0),(0,1),(0,-1))): o[y][x]=1
    return o
def bytes_of(im): return [b for y in range(0,len(im),16) for x in range(0,len(im[0]),8) for q in(0,8) for b in tilebytes(cut(im,x,y+q))]
define('S_SPA',len(spr)); define('S_SPB',len(spr)+8); define('S_OVER',len(spr)+16); define('S_POD',len(spr)+24); define('ZSPR_N',28)
for _ in range(28): spr.append([0]*32)
zs=[]
# zone 1: lamp warden (closed / charging), rear scooter (2 frames)
zs+=bytes_of(art(lambda po,bx,el:(el((1,1,15,14),2),el((3,3,13,12),3),el((5,5,11,11),8),bx(7,0,1,3,4),bx(2,7,2,2,11))))
zs+=bytes_of(art(lambda po,bx,el:(el((1,1,15,14),2),el((3,3,13,12),10),el((5,5,11,11),11),bx(7,6,1,3,4),bx(7,0,1,3,4),bx(2,7,2,2,9))))
for f in(0,1): zs+=bytes_of(art(lambda po,bx,el:(po([(7,0),(5,4),(5,12),(7,14)],10),bx(6,4,2,4,7),bx(2,8,2,5,3),bx(4,9,1,2,2),bx(6,13,2,3 if f else 2,11),bx(2,13,2,2 if f else 1,11))))
ov=[]
def sheet(f): return bytes_of([[f(x,y) for x in range(16)] for y in range(16)])
zs+=sheet(lambda x,y: 4 if 4<=x-y//4<=9 and 3<=y<=9 and (y%3 or x%2) else 3 if 4<=x-y//4<=10 and 3<=y<=10 else 0)      # loose sheets of paper
zs+=sheet(lambda x,y: 3 if abs(x-7)<4-abs(y-7)//2 and y%2 else 4 if abs(x-7)<4-abs(y-7)//2 else 0)
def pods(a,b,c): 
    L=[[0]*8 for _ in range(16)]
    for y in range(1,15):
        for x in range(1,7): L[y][x]=1 if y in(1,14) or x in(1,6) else a if x<4 else b
    for y in(6,7,8): 
        for x in(3,4): L[y][x]=c
    L[12][3]=L[12][4]=11
    return [v for q in(0,8) for v in tilebytes([r[:] for r in L[q:q+8]])]+[v for q in(0,8) for v in tilebytes([r[::-1] for r in L[q:q+8]])]
zs+=pods(5,2,9)
# zone 2: burrower (closed / open), sail
zs+=bytes_of(art(lambda po,bx,el:(el((2,4,14,14),8),el((4,6,12,12),2),bx(6,8,2,1,10))))
zs+=bytes_of(art(lambda po,bx,el:(el((1,1,15,15),10),el((3,3,13,13),8),el((5,5,11,11),1),bx(7,7,1,2,9),bx(1,1,2,2,4),bx(1,13,2,2,4))))
for f in(0,1): zs+=bytes_of(art(lambda po,bx,el:(po([(7,1),(0,8+f*2),(2,11+f),(7,9)],3),po([(7,3),(3,8+f),(7,8)],4),bx(7,2,1,12,10),bx(5,11,3,3,8),bx(6,12,1,1,11))))
zs+=sheet(lambda x,y: 10 if (x-7)**2+(y-7)**2<30 and (x*3+y*5)%4==0 else 8 if (x-7)**2+(y-7)**2<34 and (x*5+y*3)%5==0 else 0)       # tumbling scrub
zs+=sheet(lambda x,y: 10 if (x-7)**2+(y-7)**2<30 and (x*5-y*3)%4==0 else 8 if (x-7)**2+(y-7)**2<34 and (x*3-y*5)%5==0 else 0)
zs+=pods(10,8,11)
# zone 3: bell (wide / narrow), harpooner (closed / open)
zs+=bytes_of(art(lambda po,bx,el:(el((0,1,15,11),12),el((3,2,12,8),13),bx(5,4,2,1,4),bx(2,11,1,4,7),bx(5,11,1,5,7))))
zs+=bytes_of(art(lambda po,bx,el:(el((3,0,12,12),12),el((5,1,10,9),13),bx(6,3,1,2,4),bx(4,12,1,3,7),bx(7,12,1,4,7))))
zs+=bytes_of(art(lambda po,bx,el:(el((2,2,13,13),5),el((4,4,11,11),2),bx(0,7,5,2,3),bx(7,6,1,3,11))))
zs+=bytes_of(art(lambda po,bx,el:(el((2,2,13,13),5),el((4,4,11,11),2),bx(0,7,3,2,4),bx(7,6,1,3,9))))
gull=lambda f:sheet(lambda x,y: 4 if abs((y-7)-(abs(x-7.5)*(.55 if f else -.35)))<1.3 and 0<x<15 else 3 if abs(x-7.5)<1.5 and 5<y<11 else 0)
zs+=gull(0)+gull(1)+pods(6,5,14)
# zone 4: slag ball (2 turns), smith (shut / open)
for f in(0,1): zs+=bytes_of([[0 if (x-7.5)**2+(y-7.5)**2>56 else 1 if (x-7.5)**2+(y-7.5)**2>44 else 11 if ((x+y+f*3)%6==0) else 9 if ((x-y+f*3)%5==0) else 8 for x in range(16)] for y in range(16)])
zs+=bytes_of(art(lambda po,bx,el:(bx(1,2,7,12,3),bx(2,3,6,10,2),bx(2,3,6,1,4),bx(3,6,1,1,4),bx(3,10,1,1,4),bx(7,2,1,12,1))))
zs+=bytes_of(art(lambda po,bx,el:(bx(0,2,4,12,3),bx(1,3,2,10,2),bx(4,4,4,8,8),bx(5,5,3,6,9),bx(6,6,2,4,11))))
emb=lambda f:sheet(lambda x,y: (11 if (x+y)%3 else 10) if (x*7+y*13+f*5)%37<2 else 9 if (x*11+y*5+f*9)%41<1 else 0)
zs+=emb(0)+emb(1)+pods(12,8,11)
assert len(zs)==4*28*32,len(zs); emit(A,'zspr_gfx',zs)
# the Thresher: a road-eating machine that hunts from behind in zone 2 (borrows the boss tiles)
th=Image.new('L',(32,32),0); d=ImageDraw.Draw(th)
for x in range(0,16,4): d.polygon([(x,9),(x+2,1),(x+4,9)],fill=4 if x%8 else 3)
d.rectangle((0,8,15,13),fill=9); d.rectangle((0,10,15,11),fill=11); d.rectangle((2,14,15,29),fill=2); d.rectangle((4,16,15,27),fill=8); d.rectangle((9,18,15,24),fill=1); d.rectangle((11,19,15,22),fill=10); d.rectangle((0,16,2,29),fill=3)
tp=[[th.getpixel((x if x<16 else 31-x,y)) for x in range(32)] for y in range(32)]
tb=[]
for y in(0,16):
    for x in range(0,32,8): tb+=tilebytes(cut(tp,x,y))+tilebytes(cut(tp,x,y+8))
emit(B,'chase_gfx',tb)
define('S_BOSS',len(spr)); define('SPR_N',len(spr)); assert len(spr)+16<=192
emit(A,'spr_gfx',sum(spr,[]))
# bosses 32x32: drawn as a left half with polygons, mirrored, outlined
def boss(t):
    im=Image.new('L',(32,32),0); d=ImageDraw.Draw(im)
    po=lambda p,c: d.polygon(p,fill=c); bx=lambda x,y,w,h,c: d.rectangle((x,y,x+w-1,y+h-1),fill=c)
    if t==0:   # signal warden: gantry with twin lamps
        bx(2,3,14,8,3); bx(2,3,14,2,4); bx(4,6,12,3,2); po([(6,10),(16,10),(16,29),(12,26),(9,18)],5); po([(9,11),(16,11),(16,22),(12,18)],6)
        bx(1,9,6,11,2); bx(2,10,4,4,9); bx(3,11,2,2,11); bx(2,15,4,4,10); bx(13,13,3,6,1); bx(14,14,2,4,9); bx(15,15,1,2,4); bx(2,21,4,4,3); bx(3,25,2,3,2)
    elif t==1: # dredger: wheel jaws
        d.ellipse((1,10,13,28),fill=8); d.ellipse((3,12,11,26),fill=10); d.ellipse((5,15,9,23),fill=2)
        for y in range(10,29,4): bx(0,y,3,2,3)
        po([(8,2),(16,2),(16,24),(12,20),(8,12)],3); po([(10,3),(16,3),(16,10),(11,9)],4); bx(12,12,4,7,2); bx(13,13,3,4,11); bx(15,14,1,2,9); bx(12,24,2,6,3); 
    elif t==2: # tide leviathan: ray craft
        po([(0,18),(8,8),(16,3),(16,28),(11,24),(6,22)],5); po([(3,17),(9,10),(16,6),(16,16),(9,18)],6); po([(8,13),(16,9),(16,12),(9,15)],7)
        bx(12,17,4,5,1); bx(13,18,3,3,14); bx(15,19,1,1,4); bx(3,18,3,8,2); bx(4,24,1,4,11); bx(14,25,2,6,3); bx(8,20,2,5,12)
    else:      # smelter core
        d.ellipse((2,2,30,30),fill=2); d.ellipse((4,4,28,28),fill=12); d.ellipse((7,7,25,25),fill=8); d.ellipse((9,9,23,23),fill=9); d.ellipse((11,11,21,21),fill=10); d.ellipse((13,13,19,19),fill=11)
        bx(15,14,1,3,4); bx(0,12,6,8,3); bx(0,12,6,2,4); bx(1,20,3,7,2); bx(4,3,4,4,3); bx(4,25,4,4,3); bx(11,0,5,4,3); bx(11,28,5,4,3)
        for k in range(5,28,3): im.putpixel((8 if k%2 else 7,k),13)
    p=[[im.getpixel((x,y)) for x in range(16)] for y in range(32)]
    p=[r+r[::-1] for r in p]; o=[r[:] for r in p]
    for y in range(32):
        for x in range(32):
            if p[y][x]:
                for a,b in((1,0),(-1,0),(0,1),(0,-1)):
                    if not(0<=x+a<32 and 0<=y+b<32) or p[y+b][x+a]==0: o[y][x]=1
    return o
bg=[]
for t in range(4):
    im=boss(t)
    for y in(0,16):
        for x in range(0,32,8): bg+=tilebytes(cut(im,x,y))+tilebytes(cut(im,x,y+8))
emit(B,'boss_gfx',bg)
# ------------------------------------------------------------------ title: logo + near-deck layer
logo=[[15]*192 for _ in range(96)]
def word(t,S,oy,ox,ramp,shear):
    pts={}
    for i,ch in enumerate(t):
        g=glyph(ch)
        for y in range(7*S):
            for x in range(5*S):
                if g[y//S][x//S]: pts[(ox+i*6*S+x+(7*S-y)//shear,oy+y)]=y
    for (x,y) in pts:
        for a in range(-1,4):
            for b in range(-1,4):
                if a+b<5 and (x+a,y+b) not in pts: logo[y+b][x+a]=1 if a<2 and b<2 else 5
    for (x,y),k in pts.items():
        c=ramp[k*len(ramp)//(7*S)]
        if (x-1,y) not in pts or (x,y-1) not in pts: c=4
        logo[y][x]=c
word('VIADUCT',4,4,8,[4,7,7,6,6,5],5)
word('ZERO',6,40,20,[4,11,11,10,10,9],5)
for y,l,c in((58,14,10),(64,10,9),(70,6,8)):
    pass
tiles={};tl=[];mp=[]
LT=304
for y in range(0,88,8):
    for x in range(0,192,8):
        k=tuple(tilebytes(cut(logo,x,y)))
        if k not in tiles: tiles[k]=len(tl); tl.append(k)
        mp.append((LT+tiles[k])|0x800)
print('logo tiles',len(tl)); define('LOGO_T',LT); define('LOGO_W',24); define('LOGO_H',11); assert LT+len(tl)<=448
LOGO=len(tl)
emit(B,'logo_gfx',sum(map(list,tl),[])); emit(B,'logo_map',mp,'unsigned int')
nr=C(32,32,2)
for y in range(32):
    for x in range(4): nr.px(x,y,[1,4,4,14][x])
    if y%16<8: nr.px(18,y,5); nr.px(19,y,5)
    nr.px(31,y,14)
for x,y in((8,3),(12,9),(24,14),(9,20),(27,26),(22,29),(14,25),(28,6)): nr.px(x,y,3)
nr.box(4,15,28,1,1); nr.box(4,16,28,1,3)
emit(B,'near_gfx',column_major(nr))
# ------------------------------------------------------------------ stages: deck silhouettes -> autotiled rows
def spans(k,i,n):
    s=set(); R=lambda a,b:s.update(range(a,b+1))
    if k=='wide':R(3,20)
    elif k=='center':R(7,16)
    elif k=='left':R(1,11)
    elif k=='right':R(12,22)
    elif k=='split':R(1,7);R(16,22)
    elif k=='narrow':R(9,14)
    elif k=='ring':
        R(3,20)
        if 4<=i<n-4: s-=set(range(9,15))
    elif k=='notch':
        R(3,20)
        if (i//8)%2: s-=set(range(3,8))
        else: s-=set(range(16,21))
    elif k=='weave':
        c=11+int(round(5*math.sin(2*math.pi*i/64))); R(c-4,c+5)
    elif k=='stairR':a=min(1+3*(i//6),12);R(a,a+10)
    elif k=='stairL':a=max(12-3*(i//6),1);R(a,a+10)
    elif k=='triple':R(1,5);R(9,14);R(18,22)
    elif k=='jump':
        if i<16: R(8,15)
        elif i>=28: R(5,18)
    elif k=='crumble':R(2,20)
    elif k=='fork':R(1,9);R(16,21)
    elif k=='forkL':R(2,7);R(13,21)
    elif k=='tunnel':R(5,18)
    return s
W,J=('wide',16),('jump',40)
STG=[
 [('wide',40),('ring',32),('wide',24),('split',40),W,('left',24),('stairR',24),('right',24),('wide',24),('fork',48),W,('weave',64),('center',16),J,W,('tunnel',96),W,('notch',48),('crumble',40),W,('triple',40),('wide',24),('forkL',48),W,('ring',40),('wide',48)],
 [('wide',24),('center',32),J,('wide',16),('left',24),('stairR',24),('right',24),W,('fork',56),W,('narrow',24),('weave',64),('center',16),('crumble',48),('wide',120),('ring',32),('triple',40),W,J,W,('stairR',24),('right',16),W,('forkL',56),('notch',48),('center',24),('wide',48)],
 [('wide',24),('triple',48),W,('narrow',24),J,('weave',64),W,('fork',56),W,('left',16),('stairR',24),('right',16),('stairL',24),('left',16),W,('crumble',56),('ring',40),('center',120),('narrow',16),J,('weave',64),('notch',56),W,('forkL',56),W,('triple',32),('wide',48)],
 [('wide',24),('split',32),W,('narrow',16),('weave',64),J,W,('crumble',56),W,('fork',64),W,('ring',40),('triple',48),W,('narrow',16),J,('notch',56),('left',16),('stairR',24),('right',16),('crumble',64),W,('tunnel',72),W,('forkL',64),W,('narrow',16),J,('weave',64),('narrow',16),('wide',56)]]
def check_road(s,rows):
    '''No unfair traps: a rig moves at most 3 columns per 4 rows. A spot from which falling is certain
    may exist only a few rows before the drop, never at the start of a long dead-end lane.'''
    n=len(rows); ok=lambda r,c: 0<=c<24 and c in rows[r]
    doom=[{c:0 for c in rows[r]} for r in range(n)]          # rows spent doomed from here on (0 = safe)
    for r in range(n-5,-1,-1):
        for c in rows[r]:
            best=None
            for d in range(-3,4):
                if all(ok(r+i,c+int(round(d*i/4))) for i in range(1,5)):
                    v=doom[r+4][c+d]; best=v if best is None else min(best,v)
            doom[r][c]=1 if best is None else (best+4 if best else 0)
    m=max(max(x.values()) for x in doom); assert doom[4][11]==0
    print('stage',s,'longest warning-free trap (rows)',m); assert m<=14,m
lens=[];woff=[];waves=[];SBK={3:[],4:[],14:[],15:[]}; ZB=[3,4,14,15]
D_DRONE,D_TRIKE,D_HAUL,D_TUR,D_SWOOP,D_CRATE,D_SPA,D_BOSS,D_SPB=1,2,3,4,5,7,8,9,10
EV_TUN,EV_TUNX,EV_CHASE,EV_CHASEX,EV_WIND,EV_WINDX=20,21,22,23,24,25
for s,st in enumerate(STG):
    rs=[]; hz={}; ev=[]; free=[]                       # hz[(row,col)] = hazard tile
    for k,n in st:
        b=len(rs)
        rs+=[(spans(k,i,n),k,i) for i in range(n)]
        def bar(r,c,w):
            for q in range(w): hz[(b+r,c+q)]=BAR+(0 if q==0 else 2 if q==w-1 else 1)
        def oilat(r,c):
            for q in range(4): hz[(b+r+1-q//2,c+q%2)]=OIL+q
        if k=='jump':
            for c in range(8,16):
                hz[(b+13,c)]=RAMP; hz[(b+14,c)]=RAMP; hz[(b+15,c)]=RAMP+1
            free.append((b+4,b+34))
        elif k=='crumble':
            for r in range(6,n-4):
                for c in range(10,21): hz[(b+r,c)]=CRU+(r*5+c*3)%2
            ev+=[(b+n//2-2,D_CRATE,8*15)]
        elif k in('fork','forkL'):
            lo,hi=(16,21) if k=='fork' else (2,7)
            for q,r in enumerate(range(10,n-8,14 if s<2 else 11)):
                if q%2==0: bar(r,lo+(1 if q%4 else 3),2)
                else: oilat(r,lo+2)
            ev+=[(b+20,D_CRATE,8*(lo+1)),(b+n-14,D_CRATE,8*(lo+3))]+([(b+n-26,D_CRATE,8*(lo+2))] if n>50 else [])
        elif k=='wide' and n>=40 and b>30:
            for q,r in enumerate(range(10,n-10,14)): bar(r,[5,14,9][q%3],3)
        elif k=='ring': oilat(n//2,4); oilat(n//2+8 if n>32 else n//2+6,17)
        elif k=='split' : bar(n//2,2 if s%2 else 19,2); oilat(n//2+8,18 if s%2 else 4)
        elif k=='notch': oilat(n//2-2,11)
        elif k=='tunnel':
            ev+=[(b-1,EV_TUN,0),(b+n-2,EV_TUNX,0)]
            for q,r in enumerate(range(14,n-10,16)): bar(r,[6,14,10][q%3],3)
        elif k=='center' and n>=100:
            ev+=[(b+4,EV_WIND,0),(b+n-6,EV_WINDX,0)]
        if k=='wide' and n>=100: ev+=[(b+2,EV_CHASE,80),(b+n-22,EV_CHASEX,0)]
        if s==3 and k=='weave': ev+=[(b+2,EV_WIND,0),(b+n-4,EV_WINDX,0)]
    N=len(rs)
    chk=[]
    for r,(sp,k,i) in enumerate(rs):                   # the guaranteed way through: no crumbling road, no barriers, ramps carry over gaps
        q={c for c in sp if hz.get((r,c),0) not in(CRU,CRU+1)}
        if k=='jump' and 16<=i<28: q=set(range(8,16))
        chk.append(q)
    check_road(s,chk)
    for (r,c),t in hz.items():
        if BAR<=t<BAR+3:
            L_=c
            free_l=[x for x in rs[r][0] if not BAR<=hz.get((r,x),0)<BAR+3]
            run=best=0
            for x in range(25):
                run=run+1 if x in free_l else 0; best=max(best,run)
            assert best>=3,('barrier blocks the lane',s,r,rs[r][1])
    rs+=[(spans('wide',0,1),'wide',i) for i in range(16)]
    uniq={};seq=[]
    for y,(sp,k,i) in enumerate(rs):
        up=rs[y+1][0] if y+1<len(rs) else sp; dn=rs[y-1][0] if y else sp
        row=[]
        for x in range(24):
            if x not in sp: row.append(0); continue
            if (y,x) in hz: row.append(hz[(y,x)]); continue
            m=(x-1 not in sp)|((x+1 not in sp)<<1)|((x not in up)<<2)|((x not in dn)<<3)
            t=DECK+m
            if m==0:
                L=x
                while L-1 in sp:L-=1
                Rr=x
                while Rr+1 in sp:Rr+=1
                w=Rr-L+1; j=y%16; pos=x-L
                if w>=16 and pos in(5,12) and j%8<4: t=F0+3
                elif w in(10,11,14) and pos==w//2 and j%8<4: t=F0+3
                elif w<=8 and j==9 and pos in(w//2-1,w//2): t=F0+6
                elif j==15: t=F0+7
                elif j==5 and pos in(2,w-3) and w>8: t=F0+4
                elif (x*7+j*5+(x*j)%3)%17==0: t=F0+1
                elif (x*5+j*3)%19==0: t=F0+2
                elif s in(1,3) and (x*3+j*7)%31==4: t=F0+5
            row.append(t)
        row=tuple(row)
        if row not in uniq: uniq[row]=len(uniq)
        seq.append(uniq[row])
    print('stage',s,'rows',N,'uniq',len(uniq),'bytes',len(uniq)*24+2*len(seq)); assert len(uniq)*24+2*len(seq)<=16384
    emit(SBK[ZB[s]],f'rows{s}',[v for r in uniq for v in r]); emit(SBK[ZB[s]],f'ids{s}',seq,'unsigned int'); lens.append(N)
    # ---- a sensible driving line for the test driver: centre column for every row
    INF=10**9; cols=range(2,23); n_=N
    def rowcost(r,c):
        q=chk[r]
        if not {c-1,c}<=q: return INF                  # rig centre sits on the border between columns c-1 and c
        p=0
        for d in(2,3): p+=(c-d not in q)*(6 if d==2 else 2)+(c+d-1 not in q)*(6 if d==2 else 2)
        for d in range(-2,2):
            h=hz.get((r,c+d),0)
            if BAR<=h<BAR+3: p+=400
            elif OIL<=h<OIL+4: p+=40
        return p
    best=[{c:(rowcost(n_-1,c),0) for c in cols}]
    for r in range(n_-2,-1,-1):
        nx=best[-1]; cur={}
        for c in cols:
            w_=rowcost(r,c); o=min((nx[c+d][0]+(9 if d else 0),c+d) for d in(-1,0,1) if c+d in nx); cur[c]=(min(INF,w_+o[0]),o[1])
        best.append(cur)
    best.reverse(); c=min(range(10,14),key=lambda c:best[0][c][0]); line=[]
    for r in range(n_): line.append(c*8-8); c=best[r][c][1]
    assert best[0][12][0]<INF,'no line'
    emit(SBK[ZB[s]],f'line{s}',line)
    # ---- enemy waves
    r=34; w=0
    def clean(q,c): return 0<=q<N and c in rs[q][0] and not hz.get((q,c))
    def road_x(r,n,want):
        cs=[c for c in range(1,22) if all(clean(q,X) for q in range(r-2,min(r+n,N)) for X in(c-1,c,c+1,c+2))]
        return 8*min(cs,key=lambda c:(abs(8*c-want),random.random())) if cs else None
    quiet=[(a-4,b_) for a,b_ in free]
    ch0=[a for a,t,_ in ev if t==EV_CHASE]; ch1=[a for a,t,_ in ev if t==EV_CHASEX]
    order=[['drones','spa','swoops','trikes','turrets','spb','haul','drones2','swoopX','spa','mix','spb'],
           ['drones','spb','turrets','spa','haul','swoopX','spa','trikes','drones2','spb','mix','haul'],
           ['swoops','spa','trikes','spb','haul','drones2','spa','turrets','mix','spb','swoopX','haul'],
           ['drones','spb','spa','turrets','haul','swoopX','spa','trikes','spb','mix','drones2','haul']][s]
    while r<N-26:
        qz=[b_ for a,b_ in quiet if a<=r<b_]
        if qz: r=qz[0]; continue
        o=order[w%len(order)]
        if ch0 and ch0[0]<=r<ch1[0]: o=['drones','swoops','drones2'][w%3]            # keep the chase readable
        x=random.choice([24,56,88,120,150])
        if o=='drones': ev+=[(r+4*i,D_DRONE,x) for i in range(4+s//2)]; r+=24
        elif o=='drones2': ev+=[(r+5*i,D_DRONE,32 if i%2 else 136) for i in range(6)]; r+=30
        elif o=='trikes':
            for i in range(2+(s>1)):
                x=road_x(r+9*i,14,[40,130,85][i]); ev.append((r+9*i,D_TRIKE,x) if x else (r+9*i,D_DRONE,88))
            r+=28
        elif o=='swoops':
            sd=random.choice([8,164]); ev+=[(r+4*i,D_SWOOP,sd) for i in range(4)]; r+=22
        elif o=='swoopX': ev+=[(r+6*(i//2),D_SWOOP,8 if i%2 else 164) for i in range(6)]; r+=28
        elif o=='haul':
            q=next((q for q in range(r,r+30) if q<N-20 and road_x(q,14,84)),None)
            if q: ev.append((q,D_HAUL,road_x(q,14,random.choice([48,84,120])))); r=q
            r+=30
        elif o=='turrets':
            for i in range(3+s//2):
                q=r+8*i; c=[x for x in range(1,21) if all(clean(q+Y,X) for X in(x,x+1) for Y in(-2,-1,0,1))]
                if c: ev.append((q,D_TUR,8*random.choice(c)))
            r+=30
        elif o=='spa':
            if s in(1,):                               # burrowers sit in the road
                for i in range(3):
                    q=r+8*i; c=[x for x in range(1,21) if all(clean(q+Y,X) for X in(x,x+1) for Y in(-2,-1,0,1))]
                    if c: ev.append((q,D_SPA,8*random.choice(c)))
            elif s==3:
                for i in range(2):
                    x=road_x(r+10*i,8,[60,120][i]); ev+=[(r+10*i,D_SPA,x)] if x else []
            else: ev+=[(r+8*i,D_SPA,[40,130,88][i]) for i in range(2+(s>1))]
            r+=28
        elif o=='spb':
            if s==0: ev+=[(r+7*i,D_SPB,x) for i,x in enumerate([60,116,88])]
            elif s==1: ev+=[(r+9*i,D_SPB,[50,120][i]) for i in range(2)]
            elif s==2: ev+=[(r+7*i,D_SPB,[2,170][i%2]) for i in range(4)]
            else: ev+=[(r+12*i,D_SPB,[50,124][i]) for i in range(2)]
            r+=28
        elif o=='mix': ev+=[(r,D_TRIKE,x) for x in [road_x(r,14,84)] if x]+[(r+6,D_DRONE,24),(r+6,D_DRONE,144),(r+14,D_SWOOP,8),(r+14,D_SWOOP,164)]; r+=28
        r-=s; w+=1
    ev=[e for e in ev if e[0]<N-14 or e[1]>=20]
    ev.sort(key=lambda e:e[0]); ev.append((N-4,D_BOSS,80)); woff.append(len(waves)); p=0
    for (a,t,x) in ev:
        while a-p>250: waves+=[250,0,0]; p+=250
        waves+=[a-p,t,x]; p=a
    waves+=[255,255,0]
emit(G,'stage_len',lens,'unsigned int')
emit(G,'wave_data',waves); emit(G,'wave_off',woff,'unsigned int')
TP=[]
for t in range(4):                            # tunnel light: the same road, darker, with warm lamps
    q=list(PAL[t]); q[2]=(0,0,1) if t!=3 else (0,0,1); q[3]=(1,1,1); q[4]=(2,2,1); q[14]=(0,0,0); q[5]=(3,3,0); TP+=[rgb(*c) for c in q]
emit(G,'pal_tun',TP)
emit(G,'sin_w',[16*int(round(26*math.sin(2*math.pi*i/64))) for i in range(64)],'int')
emit(G,'sin_v',[int(round(26*math.sin(2*math.pi*i/64))) for i in range(64)],'signed char')
# aim directions: 16 dirs, speed ~1.6px (x16)
emit(G,'dir_x',[int(round(26*math.sin(2*math.pi*i/16))) for i in range(16)],'signed char')
emit(G,'dir_y',[int(round(26*math.cos(2*math.pi*i/16))) for i in range(16)],'signed char')
# ------------------------------------------------------------------ music (tools/music.py) and sound effects: banks 5-7
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); sys.dont_write_bytecode=True
import music
from music import tone as ptone, vol, per
def tone(ch,m): return ptone(ch,per(m))
MB={5:[],6:[],7:[],12:[]}; msz={5:0,6:0,7:0,12:0}
for k,v in music.build()[1].items():
    q={'mus_z1':6,'mus_z2':6,'mus_z3':7,'mus_z4':7,'mus_intro':12,'mus_end':12}.get(k,5); msz[q]+=emit(MB[q],k,v); define('B_'+k,q)
def sfx(name,frames):
    o=[]
    for f in frames: o+=f+[0x38]
    msz[5]+=emit(MB[5],name,o+[0])
def sweep(ch,ms,vs): return [tone(ch,m)+vol(ch,v) for m,v in zip(ms,vs)]
sfx('sfx_shot',sweep(2,[93,85,77],[7,6,4])+[vol(2,0)])      # short, so the second voice comes straight back
sfx('sfx_pick',sweep(2,[72,72,76,76,79,79,84,84,84],[11]*6+[11,8,5])+[vol(2,0)])
sfx('sfx_expl',[[0xE5]+vol(3,14)]+[vol(3,v) for v in(14,13,12,11,10,8,7,5,4,3,2)]+[vol(3,0)])
sfx('sfx_hit',[[0xE4]+vol(3,8),vol(3,4),vol(3,0)])
sfx('sfx_hurt',[tone(2,m)+vol(2,12)+[0xE6]+vol(3,13) for m in(60,55,50,54,49,45,48,45)]+[vol(2,0)+vol(3,0)])
sfx('sfx_fall',[tone(2,92-i*1.1)+vol(2,max(3,13-i//4)) for i in range(38)]+[vol(2,0)])
sfx('sfx_jump',sweep(2,[60+i*2 for i in range(16)],[12]*8+[11,10,9,8,7,6,5,4])+[vol(2,0)])
sfx('sfx_skid',[tone(2,84+(i%3)*3)+vol(2,8)+[0xE4]+vol(3,8) for i in range(12)]+[vol(2,0)+vol(3,0)])
sfx('sfx_warn',(sweep(2,[91]*3,[11]*3)+[vol(2,0)]*2)*2+[vol(2,0)])
sfx('sfx_blip',sweep(2,[79,86],[9,7])+[vol(2,0)])
sfx('sfx_crack',[[0xE6]+vol(3,11),vol(3,7),[0xE5]+vol(3,9),vol(3,5),vol(3,2),vol(3,0)])
sfx('sfx_bomb',[tone(2,90-i*1.4)+vol(2,max(2,13-i//4))+[0xE6 if i%2 else 0xE5]+vol(3,max(0,14-i//3)) for i in range(36)]+[vol(2,0)+vol(3,0)])
sfx('sfx_alert',sum(([tone(2,m)+vol(2,12)]*3 for m in(65,70,75,80,65,70,75,80,65,70,75,80)),[])+[vol(2,0)])
# ------------------------------------------------------------------ intro / ending pictures: one bank each
import scenes
from PIL import Image as _I
PT=128                                        # first tile slot; the last 16 slots stay free for sprites
SB={8:[],9:[],10:[],11:[]}; os.makedirs('shots',exist_ok=True)
define('PIC_T',PT)
for (nm,fn),q in zip(scenes.PICS,SB):
    im=fn(); p=im.load(); seen={}; tl=[]; mp=[]
    for y in range(0,112,8):
        for x in range(0,256,8):
            t=[[p[x+i,y+j] for i in range(8)] for j in range(8)]
            v=[t,[r[::-1] for r in t],t[::-1],[r[::-1] for r in t[::-1]]]
            for f,u in enumerate(v):
                k=tuple(map(tuple,u))
                if k in seen: mp.append((PT+seen[k])|[0,0x200,0x400,0x600][f]); break
            else: seen[tuple(map(tuple,t))]=len(tl); mp.append(PT+len(tl)); tl.append(tilebytes(t))
    print('picture',nm,'tiles',len(tl)); assert len(tl)<=304
    emit(SB[q],'pic_'+nm,sum(tl,[])); emit(SB[q],'map_'+nm,mp,'unsigned int')
    pl=scenes.PAL[{'sky':'night'}.get(nm,nm)]; o=_I.new('RGB',im.size); o.putdata([tuple(85*c for c in pl[v]) for v in im.get_flattened_data()]); o.save(f'shots/pic_{nm}.png')
for k,v in scenes.PAL.items(): emit(G,'pal_'+k,[rgb(*c) for c in v])
for q in SB: open(f'src/bank{q}.c','w').write('#include "data.h"\n'+'\n'.join(SB[q])+'\n')
for q in MB: open(f'src/bank{q}.c','w').write('#include "data.h"\n'+'\n'.join(MB[q])+'\n'); assert msz[q]<16300
print('music banks',msz)
H.append('#endif'); os.makedirs('src',exist_ok=True)
open('src/data.h','w').write('\n'.join(H)+'\n'); open('src/gfx.c','w').write('#include "data.h"\n'+'\n'.join(G)+'\n'); open('src/bank2.c','w').write('#include "data.h"\n'+'\n'.join(B)+'\n')
def sz(L): return sum((2 if ' int ' in l[:30] else 1)*(l.count(',')+1) for l in L)
SBK[13]=A
for i in SBK: open(f'src/bank{i}.c','w').write('#include "data.h"\n'+'\n'.join(SBK[i])+'\n')
print('art bank',sz(A)); assert sz(A)<16384
print('fixed',sz(G),'bank2',sz(B),'sprites',len(spr),'panel end',PANEL+len(pn),'logo end',LT+LOGO)
