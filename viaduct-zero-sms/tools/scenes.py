"""Original pictures for the intro and the ending: 256x112, 16 colours, drawn with simple shapes."""
import math, random
from PIL import Image, ImageDraw
W,H=256,112
BAY=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]]
def new(c=0): im=Image.new('L',(W,H),c); return im,ImageDraw.Draw(im)
def grad(im,y0,y1,cols):
    n=len(cols)-1
    for y in range(y0,y1):
        v=(y-y0)/(y1-y0)*n; i=min(n-1,int(v)); f=v-i
        for x in range(W): im.putpixel((x,y),cols[i+1] if f*16>BAY[y%4][x%4]+.5 else cols[i])
def skyline():
    """0-4 sky, 5 far, 6 mid, 7 near, 8 edge light, 9-11 windows (three circuits), 12-13 viaduct, 14 mist, 15 stars"""
    R=random.Random(21); im,d=new(); grad(im,0,76,[0,1,2,3,4])
    for _ in range(26): im.putpixel((R.randrange(W),R.randrange(34)),15)
    d.ellipse((196,8,214,26),fill=15); d.ellipse((190,5,208,23),fill=0); 
    for y in range(4,28):
        for x in range(188,216):
            if im.getpixel((x,y))==0 and BAY[y%4][x%4]<(y/76*4)*16-.5: im.putpixel((x,y),1)
    x=0
    while x<W:
        w=R.choice([8,16,16,24]); t=R.choice([40,48,48,56]); d.rectangle((x,t,x+w-1,H),fill=5); 
        if w==8: d.rectangle((x+3,t-7,x+4,t),fill=5)
        x+=w
    def tower(x,w,t,c,p):
        d.rectangle((x,t,x+w-1,H),fill=c); d.line((x,t,x,H),fill=8); d.line((x,t,x+w-1,t),fill=8)
        for yy in range(t+8-t%8,96,8):
            for xx in range(x,x+w,8):
                for k in(2,5):
                    if R.random()<p:
                        g=9+R.randrange(3); d.rectangle((xx+k,yy+2,xx+k+1,yy+4),fill=g)
    for x,w,t in[(8,24,40),(48,16,32),(80,32,48),(128,16,24),(152,24,40),(184,16,48),(208,24,32),(240,16,48)]: tower(x,w,t,6,.45)
    for x,w,t in[(0,16,56),(32,24,48),(64,24,56),(104,24,40),(144,16,56),(168,24,56),(200,16,48),(224,24,56)]: tower(x,w,t,7,.55)
    d.rectangle((55,20,56,32),fill=6); d.rectangle((135,10,136,24),fill=6); d.point((135,9),fill=9); d.point((55,19),fill=10)
    d.rectangle((115,28,116,40),fill=7); d.point((115,27),fill=11)
    # the viaduct
    for y in range(96,H):
        for x in range(W):
            if BAY[y%4][x%4]<(y-94): im.putpixel((x,y),14)
    for x in range(16,W,48):
        d.rectangle((x,88,x+9,H),fill=13); d.rectangle((x,88,x+1,H),fill=12); d.polygon([(x-8,88),(x+17,88),(x+9,96),(x,96)],fill=13)
    d.rectangle((0,80,W,88),fill=13); d.rectangle((0,80,W,81),fill=12); d.rectangle((0,86,W,86),fill=12)
    for x in range(4,W,16): d.rectangle((x,77,x,80),fill=12)
    return im
def core():
    """the Foundry's eye. 0 black,1-5 metal, 6-9 reds, 10-12 hot, 13 white, 14 cable, 15 lamps"""
    im,d=new(1); cx,cy=128,56
    q,dq=im,d
    for y in range(56):
        for x in range(128):
            X=127.5-x; Y=55.5-y; r=math.hypot(X,Y); a=math.atan2(Y,X); c=2
            px,py=x%32,(y+8)%32                                   # armour plates
            if px==0 or py==0: c=0
            elif px==1 or py==1: c=3
            elif px==31 or py==31: c=1
            if (px in(4,5,27,28)) and (py in(4,5,27,28)): c=4 if px in(4,27) and py in(4,27) else 0
            if 6<px<26 and py in(12,15,18): c=0
            if 6<px<26 and py in(13,16,19): c=1
            if abs(Y-28-8*math.sin(X/16))<4 and X>50: c=[14,5,14,14,0][min(4,int(Y-24-8*math.sin(X/16)))] if Y-24-8*math.sin(X/16)>=0 else 14
            if r<54: c=0
            if r<52: c=3 if (a*18/math.pi)%3<2 else 1
            if 49<r<=52: c=4
            if r<43: c=5 if r>41 else 2 if r>38 else 0
            if r<37:                                              # furnace turbine: swept blades over a hot grille
                w=(a*180/math.pi+r*1.5)%45
                c=[7,8,9,10,11][max(0,min(4,int((37-r)/7+BAY[y%4][x%4]/16)))]
                if w<25: c=2 if w>3 else 4
                if 25<=w<28: c=0
            if 35.5<r<37: c=0
            if r<15: c=0
            if r<13.5: c=5 if r>12 else 3
            if r<10: c=10 if r>7.5 else 12 if r>4 else 13
            if 58<r<66 and abs((a*4/math.pi)-1)<.13: c=15
            for xx in(x,255-x):
                for yy in(y,111-y): im.putpixel((xx,yy),c)
    return im
def courier():
    """helmet in the cab. 0 black, 1-3 cab, 4-7 helmet, 8 stripe, 9-11 visor, 12-15 passing lights (cycled)"""
    im,d=new(0)
    for y in range(H):                                            # side window: streaks repeat every 32 px
        for x in range(W):
            im.putpixel((x,y),0)
    for i,(y,l,o) in enumerate([(14,20,0),(19,12,14),(25,24,6),(33,16,20),(38,10,2),(46,22,12),(55,14,26),(61,18,4),(68,12,18)]):
        for x in range(0,W,32):
            for k in range(l): im.putpixel(((x+o+k)%W,y),12+(i+k//8)%4)
    d.rectangle((0,0,W,9),fill=1); d.rectangle((0,8,W,9),fill=3); d.rectangle((0,74,W,H),fill=1); d.rectangle((0,74,W,75),fill=3)
    for x in(0,56,192,248): d.rectangle((x,0,x+7,H),fill=2); d.rectangle((x,8,x+1,74),fill=3)
    for x in range(8,56,16):                                      # instruments
        d.rectangle((x+2,84,x+11,91),fill=0); d.rectangle((x+3,85,x+3+(x%7),86),fill=12+(x//16)%4); d.rectangle((x+3,88,x+8,89),fill=11)
        d.rectangle((x+200-8,84,x+209-8,91),fill=0); d.rectangle((x+201-8,86,x+206-8,87),fill=12+(x//16+1)%4)
    # shoulders
    d.polygon([(66,112),(72,96),(98,86),(158,86),(184,96),(190,112)],fill=5); d.polygon([(66,112),(72,96),(98,86),(104,86),(82,100),(78,112)],fill=6)
    d.polygon([(112,112),(118,92),(138,92),(144,112)],fill=4); d.rectangle((126,96,129,112),fill=8)
    d.rectangle((76,102,92,105),fill=8); d.rectangle((164,102,180,105),fill=8)
    # helmet: squared shell, chin box, one tall aerial fin
    d.polygon([(90,40),(96,24),(108,16),(146,14),(160,20),(169,34),(170,62),(164,80),(150,92),(108,92),(94,80),(88,62)],fill=6)
    d.polygon([(150,15),(160,20),(169,34),(170,62),(164,80),(150,92),(140,92),(154,76),(158,56),(156,34)],fill=5)
    d.polygon([(96,26),(108,17),(138,15),(136,18),(112,21),(100,30)],fill=7)
    d.polygon([(102,24),(116,15),(150,12),(168,22),(180,40),(164,34),(148,24),(122,24)],fill=8); d.line((116,15,150,12),fill=7)   # low swept crest
    d.polygon([(92,40),(104,36),(148,36),(158,42),(158,58),(148,66),(106,66),(92,58)],fill=4)      # visor frame
    d.polygon([(95,43),(105,39),(147,39),(155,44),(155,56),(146,63),(107,63),(95,56)],fill=9)
    d.polygon([(95,43),(105,39),(147,39),(155,44),(155,47),(95,48)],fill=10)
    d.polygon([(100,45),(112,41),(118,41),(106,56),(100,54)],fill=11)
    for i,y in enumerate((50,54,58)):
        for x in range(112,152): im.putpixel((x,y),12+((x//8)+i)%4)
    for x in range(108,150,8): d.rectangle((x,74,x+4,86),fill=4); d.line((x,74,x,86),fill=7)         # breather
    d.ellipse((160,46,176,64),fill=4); d.ellipse((163,49,173,61),fill=8); d.ellipse((166,52,170,58),fill=7)
    return im
def dawn():
    """the open road. 0-4 sky, 5 sun, 6 hills, 7 road, 8-11 road marks (cycled), 12 rail, 13-15 rig + 5,0"""
    im,d=new(); hz=46; grad(im,0,hz,[0,1,2,3,4])
    for y in range(H):
        for x in range(128):
            X=127.5-x; dy=y-hz
            if y<hz:
                r=math.hypot(X,hz-y)
                c=im.getpixel((x,y))
                if r<22: c=5
                elif r<34 and BAY[y%4][x%4]<(34-r)*1.2: c=5 if r<27 else 4
                h=6+5*math.sin(X/17+1)+3*math.sin(X/7)
                if X>30 and hz-y<h*min(1,(X-30)/20): c=6
                bx=int(X)//8
                if X>48 and hz-y<[14,22,10,18,26,12,20,8,16,24][bx%10] and int(X)%8<6: c=6
            else:
                z=60/(dy+1.5); p=int(z*3.2+40)%4; hw=5+dy*1.45
                c=[1,2,3][0 if BAY[y%4][x%4]>dy/5 else 1] if dy>3 else 6
                if BAY[y%4][x%4]==0 and dy>8: c=3
                if X<hw+3+dy*.09: c=12
                if X<hw: c=7
                if hw*.42<X<hw*.42+1+dy*.05: c=8+p
                if hw+3+dy*.09<X<hw+5+dy*.16 and p==0 and dy>6: c=12
            im.putpixel((x,y),c); im.putpixel((255-x,y),c)
    h=Image.new('L',(128,H),255); e=ImageDraw.Draw(h)             # the rig from behind (left half)
    e.polygon([(127,64),(122,66),(116,78),(112,90),(127,96)],fill=14); e.polygon([(127,64),(122,66),(120,74),(127,72)],fill=15)
    e.polygon([(127,76),(121,78),(119,84),(127,85)],fill=13)
    e.polygon([(114,84),(100,86),(98,92),(112,95)],fill=14); e.line((100,86,114,84),fill=15)
    e.polygon([(92,76),(100,74),(103,80),(103,98),(98,102),(91,100),(88,92)],fill=14); e.polygon([(92,76),(100,74),(101,77),(93,79)],fill=15)
    e.rectangle((91,86,101,97),fill=13); e.rectangle((93,88,99,95),fill=8); e.rectangle((95,90,97,93),fill=5)
    e.rectangle((115,88,127,95),fill=13); e.rectangle((118,90,127,93),fill=9)
    p=h.load(); o={}
    for y in range(H):
        for x in range(128):
            if p[x,y]==255 and any(0<=x+a<128 and 0<=y+b<H and p[x+a,y+b]!=255 for a,b in((1,0),(-1,0),(0,1),(0,-1))): o[x,y]=13
    for y in range(H):
        for x in range(128):
            c=o.get((x,y),p[x,y])
            if c!=255: im.putpixel((x,y),c); im.putpixel((255-x,y),c)
    for x in list(range(86,106))+list(range(112,128)):            # shadow on the road
        for y in(104,105,106):
            if (x+y)%2==0: im.putpixel((x,y),13); im.putpixel((255-x,y),13)
    return im
PAL={'night':[(0,0,0),(0,0,1),(0,0,1),(1,0,1),(1,0,2),(0,0,1),(0,1,1),(0,0,1),(1,1,2),(3,3,1),(3,2,0),(1,3,3),(2,2,3),(1,1,1),(1,0,1),(3,3,3)],
 'dead':[(0,0,0),(0,0,0),(0,0,1),(0,0,1),(0,0,1),(0,0,0),(0,0,0),(0,0,0),(0,0,1),(0,0,0),(0,0,0),(0,0,0),(1,1,1),(0,0,1),(0,0,1),(2,2,2)],
 'morn':[(0,1,2),(1,1,2),(2,1,2),(3,2,1),(3,3,1),(2,1,1),(1,1,2),(1,0,1),(3,2,1),(3,3,2),(3,3,1),(3,3,3),(3,3,2),(1,1,1),(3,2,2),(3,3,3)],
 'core':[(0,0,0),(0,0,1),(1,1,1),(1,1,2),(2,2,2),(3,3,3),(1,0,0),(1,0,0),(2,0,0),(3,0,0),(3,1,0),(3,2,0),(3,3,0),(3,3,3),(1,0,1),(3,2,0)],
 'cab':[(0,0,1),(0,0,0),(1,1,1),(2,2,2),(0,1,1),(1,2,2),(2,3,3),(3,3,3),(3,1,0),(0,1,1),(0,1,2),(1,3,3),(3,2,0),(1,0,1),(1,0,1),(0,1,2)],
 'dawn':[(0,1,2),(1,1,2),(2,1,2),(3,2,1),(3,3,1),(3,3,3),(1,0,1),(1,1,1),(3,3,0),(3,3,0),(1,1,1),(1,1,1),(3,3,3),(0,0,1),(1,2,2),(3,3,3)]}
PICS=[('sky',skyline),('core',core),('cab',courier),('dawn',dawn)]
