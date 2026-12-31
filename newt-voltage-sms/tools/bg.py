"""Stage scenery, map screen, title picture. 16-colour BG palettes; 0-3 are shared HUD colours.
Roles: 4-9 backdrop, 10 solid, 11 solid light, 12 solid dark, 13 trim, 14 grey, 15 highlight."""
import math
from PIL import Image,ImageDraw
from art import new,ell,F,HERO,BOSS
C4=[(0,0,0),(3,3,3),(3,2,0),(1,1,1)]
P=lambda *c:C4+[tuple(int(x) for x in s) for s in c]
DIST=["harrow","boiler","vane","chiller","dredge","signal","prism","magna"]
PALS=[
 P('001','011','012','010','020','130','210','321','100','312','222','122'), # greenhouse
 P('100','101','210','321','110','310','112','223','001','200','222','331'), # boiler deep
 P('001','102','202','312','000','320','011','022','001','210','222','332'), # storm roofs
 P('001','012','013','123','112','333','123','333','012','023','222','233'), # cold store
 P('001','011','012','022','010','031','110','220','000','310','222','133'), # flooded docks
 P('001','111','112','222','000','330','112','223','001','300','222','332'), # night metro
 P('001','002','103','213','011','331','102','213','001','320','222','333'), # observatory
 P('110','210','220','321','100','310','111','222','000','300','222','331'), # scrap field
 P('101','201','310','320','001','331','112','222','001','310','222','332'), # expressway
 P('000','001','011','022','010','133','011','033','001','300','222','133'), # spire gate
 P('000','100','200','210','100','320','111','222','000','330','222','332'), # assembly line
 P('000','010','020','120','010','130','010','031','000','332','222','233'), # echo hall
 P('001','101','102','203','100','333','212','323','101','320','222','333')] # crown
STYLE=[0,1,2,3,6,4,5,6,4,5,1,5,5]
def bands(d,cols,ys,w=64):
    for i,c in enumerate(cols): d.rectangle([0,ys[i],w-1,(ys[i+1] if i+1<len(ys) else 176)-1],fill=c)
    for i in range(1,len(cols)):
        for x in range(0,w,2): d.point([(x,ys[i]-1),(x+1,ys[i]-3)],fill=cols[i])
        for x in range(0,w,4): d.point([(x+1,ys[i]-5)],fill=cols[i])
def b_green():
    im,d=new(64,176); d.rectangle([0,0,63,175],fill=4); d.rectangle([0,96,63,175],fill=5)
    for x in(0,32): d.line([(x,0),(x,175)],fill=6); d.line([(x+1,0),(x+1,175)],fill=5)
    for y in(0,48,96): d.line([(0,y),(63,y)],fill=6)
    d.arc([0,48,63,110],180,360,fill=6)
    for x,h in((8,40),(24,26),(40,46),(56,30)):
        t=144-h; d.line([(x,t),(x,143)],fill=7,width=2)
        for a in(-7,7): d.line([(x,t),(x+a//2,t-4)],fill=8); d.line([(x+a//2,t-4),(x+a,t+3)],fill=8); d.line([(x,t),(x+a,t-1)],fill=7)
    for x in range(0,64,16): ell(d,x+8,142,8,7,7); ell(d,x+5,140,3,2,8)
    d.rectangle([0,144,63,175],fill=0)
    for x in range(0,64,2): d.point([(x,144),(x+1,146)],fill=7)
    return im
def b_boiler():
    im,d=new(64,176); d.rectangle([0,0,63,175],fill=4)
    for y in range(0,176,16):
        for x in range(0,64,16): d.point([(x+1,y+1)],fill=5)
        d.line([(0,y),(63,y)],fill=5)
    for x,w in((8,8),(40,16)):
        d.rectangle([x,0,x+w-1,175],fill=8); d.rectangle([x+1,0,x+w//2,175],fill=6); d.line([(x+2,0),(x+2,175)],fill=7)
        for y in range(8,176,48): d.rectangle([x-1,y,x+w,y+4],fill=6); d.line([(x-1,y),(x+w,y)],fill=7); d.line([(x-1,y+5),(x+w,y+5)],fill=0)
    ell(d,24,72,7,7,14); ell(d,24,72,5.5,5.5,15); d.line([(24,72),(28,68)],fill=13); d.point([(20,72),(24,67)],fill=0)
    d.rectangle([20,112,31,127],fill=12); d.rectangle([21,114,30,125],fill=9)
    for x in(23,26,29): d.line([(x,114),(x,125)],fill=12)
    return im
def b_roofs():
    im,d=new(64,176); bands(d,(4,5,6,7),(0,56,88,112))
    for x,y in((10,12),(30,30),(52,44),(20,50)): d.point([(x,y)],fill=1)
    for x,w,h in((0,16,56),(16,16,40),(32,16,72),(48,16,48)):
        t=176-h; d.rectangle([x,t,x+w-1,175],fill=8)
        if h==72: d.polygon([(x,t),(x+8,t-14),(x+15,t)],fill=8)
        for yy in range(t+8,168,16): d.rectangle([x+3,yy,x+5,yy+3],fill=9 if (x+yy)//8%3 else 3); d.rectangle([x+10,yy,x+12,yy+3],fill=9 if (x*3+yy)//8%2 else 3)
    return im
def b_cold():
    im,d=new(64,176); d.rectangle([0,0,63,175],fill=5)
    for x in range(0,64,16): d.rectangle([x,0,x+15,7],fill=7); d.polygon([(x+1,8),(x+6,8),(x+3,20)],fill=7); d.polygon([(x+9,8),(x+13,8),(x+11,15)],fill=6)
    for y in(56,96,136):       # racks of sealed crates
        d.rectangle([0,y,63,y+3],fill=8); d.line([(0,y),(63,y)],fill=6)
        for x in(2,34): d.rectangle([x,y-18,x+17,y-1],fill=6); d.rectangle([x,y-18,x+17,y-17],fill=7); d.rectangle([x+6,y-12,x+11,y-7],fill=4); d.point([(x+8,y-10)],fill=9)
        for x in(22,54): d.rectangle([x,y-10,x+7,y-1],fill=4); d.line([(x,y-10),(x+7,y-10)],fill=6)
    for x in(0,32): d.rectangle([x,24,x+1,175],fill=8)
    d.rectangle([0,140,63,175],fill=4); return im
def b_dock():
    im,d=new(64,176); bands(d,(7,6,5,4),(0,24,72,128))
    for x in(16,48):       # pier legs and cross ties
        d.rectangle([x,0,x+7,175],fill=8); d.line([(x+1,0),(x+1,175)],fill=5)
        for y in(40,104): d.rectangle([x-2,y,x+9,y+5],fill=8); d.line([(x-2,y),(x+9,y)],fill=9)
    for x,t in((0,104),(32,80),(40,120)):
        for y in range(t,176,8): d.line([(x+2,y),(x+5,y+3)],fill=8,width=2); d.line([(x+5,y+4),(x+2,y+7)],fill=9)
    for x,y in((9,41),(25,65),(57,33),(25,113)): d.arc([x,y,x+4,y+4],0,360,fill=15)
    return im
def b_metro():
    im,d=new(64,176); d.rectangle([0,0,63,175],fill=4)
    for y in range(32,144,8):
        for x in range(0,64,16): o=8*((y//8)%2); d.rectangle([(x+o)%64,y,(x+o)%64+14,y+6],fill=5)
    d.rectangle([0,24,63,31],fill=6); d.line([(0,24),(63,24)],fill=7); d.rectangle([0,72,63,77],fill=9); d.line([(0,77),(63,77)],fill=8)
    for x in(0,): d.rectangle([x,0,x+9,175],fill=6); d.line([(x+1,0),(x+1,175)],fill=7); d.rectangle([x-1,24,x+11,31],fill=7)
    d.rectangle([20,40,35,63],fill=15); d.rectangle([22,42,33,55],fill=13); d.polygon([(24,54),(28,45),(32,54)],fill=9); d.line([(22,59),(33,59)],fill=8)
    d.rectangle([44,8,57,12],fill=1); d.line([(50,0),(50,8)],fill=7)
    d.rectangle([40,96,63,130],fill=8); d.rectangle([42,98,61,112],fill=6); d.rectangle([44,100,50,110],fill=9); d.rectangle([53,100,59,110],fill=9)
    d.rectangle([0,144,63,175],fill=8); [d.rectangle([x,150,x+7,153],fill=6) for x in range(0,64,16)]; return im
def b_prism():
    im,d=new(64,176); bands(d,(4,5,6),(0,80,136))
    for i,(x,y) in enumerate(((6,10),(22,26),(38,14),(52,34),(14,54),(44,60),(30,74))): d.point([(x,y)],fill=1); (i%2) and d.point([(x-1,y),(x+1,y),(x,y-1),(x,y+1)],fill=7)
    
    d.pieslice([4,96,60,170],180,360,fill=8); d.arc([4,96,60,170],180,360,fill=7); d.rectangle([28,92,36,132],fill=4); d.line([(32,96),(48,84)],fill=14,width=4); d.line([(46,82),(50,87)],fill=9,width=2)
    d.rectangle([0,133,63,175],fill=8); [d.rectangle([x+2,140,x+5,146],fill=9) for x in range(0,64,16)]; return im
def b_scrap():
    im,d=new(64,176); bands(d,(7,6,5,4),(0,40,76,112))
    d.polygon([(0,150),(14,104),(30,96),(44,124),(63,150)],fill=8); d.polygon([(30,150),(50,112),(63,120),(63,150)],fill=4)
    ell(d,20,124,6,6,5); ell(d,20,124,2.5,2.5,8)
    d.line([(46,30),(46,112)],fill=8,width=2); d.line([(24,34),(62,34)],fill=8,width=2); d.line([(28,34),(28,58)],fill=8); d.arc([23,54,33,66],180,360,fill=13,width=3)
    d.rectangle([0,146,63,175],fill=8); [d.point([(x+1,149),(x+5,155)],fill=5) for x in range(0,64,8)]; return im
def b_express():
    im,d=new(64,176); bands(d,(4,5,6,7),(0,48,84,108))
    for x,w,h in((0,16,56),(16,8,80),(24,16,48),(40,8,96),(48,16,64)):
        t=176-h; d.rectangle([x,t,x+w-1,175],fill=8); d.line([(x,t),(x,175)],fill=4)
        for y in range(t+8,168,16): d.rectangle([x+3,y+2,x+4,y+4],fill=9 if (x+y)//8%3 else 3)
    d.line([(44,72),(44,79)],fill=8); d.point([(44,71)],fill=13)
    for y in(20,): d.rectangle([0,y,63,y+3],fill=8); d.line([(0,y),(63,y)],fill=5)     # overhead gantry line
    for x in(8,40): d.line([(x,0),(x,20)],fill=5); d.rectangle([x-2,24,x+3,27],fill=8); d.line([(x-1,27),(x+2,27)],fill=9)
    return im
def b_spire(kind):
    im,d=new(64,176); d.rectangle([0,0,63,175],fill=4)
    for x in(0,16,32,48): d.line([(x,0),(x,175)],fill=5)
    if kind==0:
        for x,y in((8,20),(24,60),(40,100),(56,140)): d.line([(x,0),(x,y),(x+8,y+8),(x+8,175)],fill=6); ell(d,x,y,2,2,7); d.point([(x,y)],fill=9)
        for y in(40,120): d.rectangle([28,y,35,y+15],fill=8); d.rectangle([30,y+2,33,y+13],fill=7); d.line([(31,y+3),(31,y+12)],fill=9)
    elif kind==1:
        for y in(32,88,144): d.rectangle([0,y,63,y+7],fill=6); [d.polygon([(x,y+1),(x+3,y+1),(x+6,y+4),(x+3,y+6),(x,y+6),(x+3,y+4)],fill=9) for x in range(0,64,16)]; d.line([(0,y+8),(63,y+8)],fill=0)
        for x,y in((12,20),(44,76),(20,132)): d.rectangle([x-3,y-12,x+4,y+11],fill=8); d.rectangle([x-2,y-11,x+3,y-5],fill=7); d.rectangle([x-1,y-9,x+2,y-8],fill=13)
    elif kind==2:
        for x in(4,36): 
            d.rectangle([x,24,x+23,103],fill=5); d.rectangle([x+2,26,x+21,101],fill=6); d.arc([x+4,30,x+19,46],0,360,fill=9); d.line([(x+12,46),(x+12,80)],fill=9); d.line([(x+4,60),(x+20,60)],fill=9); d.line([(x+3,95),(x+3,30)],fill=7)
            d.rectangle([x-1,104,x+24,109],fill=7)
        for y in range(116,176,12): d.line([(0,y),(63,y)],fill=5)
    else:
        bands(d,(4,5,6,7),(0,60,104,140))
        for x in(8,40): d.rectangle([x,0,x+9,175],fill=5); d.line([(x,0),(x,175)],fill=7); d.line([(x+4,0),(x+4,175)],fill=9); [d.rectangle([x-2,y,x+11,y+3],fill=13) for y in(28,92,156)]
        for x,y in((28,40),(60,72),(28,120)): d.polygon([(x,y-5),(x+3,y),(x,y+5),(x-3,y)],fill=9)
    return im
def wide(b,f=None):
    im=Image.new('P',(256,176)); [im.paste(b,(x,0)) for x in range(0,256,64)]
    if f: f(ImageDraw.Draw(im))
    return im
def moon(d): ell(d,176,20,12,12,15); ell(d,171,17,3,3,14); ell(d,180,25,2,2,14); ell(d,180,14,1.5,1.5,14)
def m1(d): ell(d,176,24,6,6,15); ell(d,174,22,5,5,1)
def sun(d): ell(d,150,66,14,14,15); [d.line([(134,y),(166,y)],fill=5) for y in(66,71,75,78)]
BACKS=[wide(b_green(),m1),wide(b_boiler()),wide(b_roofs(),moon),wide(b_cold()),wide(b_dock()),wide(b_metro()),wide(b_prism(),lambda d:(ell(d,200,34,11,11,7),ell(d,197,31,9,9,9),d.line([(184,34),(216,34)],fill=13))),
 wide(b_scrap()),wide(b_express(),sun)]+[wide(b_spire(k)) for k in range(4)]
def solid(st,kind):   # top, body, deep, wall, crate, ice, right, left
    st=STYLE[st]; im,d=new(16,16); D,Lt,Dk,Tr=10,11,12,13; d.rectangle([0,0,15,15],fill=D); top=kind=='top'
    if st==0:
        for y in(0,8):
            d.line([(0,y+7),(15,y+7)],fill=12); o=0 if y==0 else 8; d.line([(0,y),(15,y)],fill=11)
            d.line([(o+7,y),(o+7,y+7)],fill=12); d.line([((o+15)%16,y),((o+15)%16,y+7)],fill=12)
        if top:
            d.rectangle([0,0,15,4],fill=8); d.line([(0,0),(15,0)],fill=9)
            for x,h in((1,8),(5,6),(8,9),(12,7)): d.line([(x,4),(x,h)],fill=8); d.point([(x+1,5)],fill=7)
        if kind=='wall': d.line([(3,0),(4,5),(2,10),(3,15)],fill=8); d.rectangle([4,3,6,5],fill=9); d.rectangle([0,9,2,11],fill=9)
    elif st==1:
        d.line([(0,0),(15,0)],fill=11); d.line([(0,0),(0,15)],fill=11); d.line([(0,15),(15,15)],fill=12); d.line([(15,0),(15,15)],fill=12)
        if kind!='deep':
            for x,y in((3,3),(12,3),(3,12),(12,12)): d.point([(x,y)],fill=11); d.point([(x+1,y+1)],fill=12)
        if top:
            for x in range(0,16,8): d.polygon([(x,1),(x+4,1),(x+1,5),(x-3,5)],fill=2); d.polygon([(x+4,1),(x+8,1),(x+5,5),(x+1,5)],fill=0)
            d.line([(0,0),(15,0)],fill=15); d.line([(0,6),(15,6)],fill=12)
        if kind=='wall': d.rectangle([5,0,10,15],fill=12); [d.rectangle([5,y,10,y+1],fill=11) for y in(2,6,10,14)]
    elif st==2:
        for y in(0,8):
            for x in range(-4 if y else 0,16,8): d.arc([x,y-4,x+7,y+6],0,180,fill=11); d.line([(x,y),(x,y+2)],fill=12)
        if top: d.rectangle([0,0,15,3],fill=13); d.line([(0,0),(15,0)],fill=2); d.line([(0,4),(15,4)],fill=12)
        if kind=='deep': d.rectangle([0,0,15,15],fill=10); d.line([(0,8),(15,8)],fill=12); d.line([(0,0),(15,0)],fill=12)
        if kind=='wall': d.rectangle([0,0,15,15],fill=10); [(d.line([(0,y),(15,y)],fill=12),d.line([(0,y+1),(15,y+1)],fill=11)) for y in(0,4,8,12)]
    elif st==3:
        d.line([(0,0),(15,0)],fill=11); d.line([(15,0),(15,15)],fill=12); d.line([(0,15),(15,15)],fill=12); d.line([(3,8),(8,3)],fill=11); 
        if kind!='deep': d.line([(9,13),(13,9)],fill=11); d.point([(4,12),(11,4)],fill=12)
        if top: d.rectangle([0,0,15,3],fill=1); [d.line([(x,4),(x,h)],fill=1) for x,h in((2,7),(6,5),(11,8),(14,6))]
        if kind=='wall': [d.line([(0,y),(15,y)],fill=12) for y in(3,7,11,15)]
    elif st==4:
        d.line([(0,15),(15,15)],fill=12); d.line([(15,0),(15,15)],fill=12); d.point([(4,5),(10,9),(6,12)],fill=12); d.point([(3,4),(11,3)],fill=11)
        if top: d.rectangle([0,0,15,3],fill=11); d.line([(0,0),(15,0)],fill=1); d.line([(0,4),(15,4)],fill=12); d.rectangle([4,1,11,2],fill=13)
        if kind=='wall': d.rectangle([3,0,4,15],fill=12); d.rectangle([11,0,12,15],fill=12); [d.line([(5,y),(10,y)],fill=11) for y in(3,11)]
    elif st==5:
        d.rectangle([1,1,14,14],outline=12); d.line([(0,0),(15,0)],fill=11)
        if kind!='deep': d.line([(4,14),(4,9),(8,5),(14,5)],fill=11); d.point([(4,9),(8,5)],fill=15)
        if top: d.rectangle([0,0,15,2],fill=13); d.line([(0,0),(15,0)],fill=15); d.line([(0,3),(15,3)],fill=12)
        if kind=='wall': d.rectangle([6,0,9,15],fill=12); d.rectangle([7,2,8,6],fill=15); d.rectangle([7,10,8,14],fill=13)
    else:
        d.line([(0,0),(15,15)],fill=11,width=2); d.line([(15,0),(0,15)],fill=11,width=2); d.rectangle([0,0,15,1],fill=11); d.rectangle([0,14,15,15],fill=12); d.point([(7,7),(8,8)],fill=12)
        if top: d.rectangle([0,0,15,4],fill=13); d.line([(0,0),(15,0)],fill=2); d.line([(0,5),(15,5)],fill=0); d.point([(3,2),(11,2)],fill=15)
        if kind=='deep': d.rectangle([0,0,15,15],fill=10); d.line([(0,0),(15,0)],fill=12); d.point([(4,6),(11,11)],fill=11)
        if kind=='wall': d.rectangle([0,0,1,15],fill=11); d.rectangle([14,0,15,15],fill=12)
    if kind=='crate':
        d.rectangle([0,0,15,15],fill=13); d.rectangle([0,0,15,15],outline=0); d.rectangle([1,1,14,14],outline=2); d.line([(3,3),(12,12)],fill=2,width=2); d.line([(12,3),(3,12)],fill=0)
    if kind=='ice': d.rectangle([0,0,15,5],fill=15); d.line([(0,0),(15,0)],fill=1); d.line([(3,4),(6,1)],fill=1); d.line([(10,4),(12,2)],fill=1); d.line([(0,6),(15,6)],fill=12)
    if kind in('right','left'):
        d.rectangle([0,0,15,6],fill=3); d.line([(0,0),(15,0)],fill=14); d.line([(0,7),(15,7)],fill=0)
        for x in(2,10): 
            q=[(x,2),(x+2,4),(x,6)] if kind=='right' else [(x+2,2),(x,4),(x+2,6)]; d.line(q,fill=2)
    return im
def overlay(base,st,kind):
    im=base.copy(); d=ImageDraw.Draw(im)
    if kind=='plat':
        d.rectangle([0,0,15,5],fill=14); d.line([(0,0),(15,0)],fill=1); d.line([(0,1),(15,1)],fill=2); d.line([(0,6),(15,6)],fill=0)
        for x in(3,11): d.rectangle([x,3,x+1,4],fill=3)
        d.line([(2,7),(5,10)],fill=14); d.line([(13,7),(10,10)],fill=14)
    if kind=='spike':
        for x in(0,8): d.polygon([(x,15),(x+3,5),(x+4,5),(x+7,15)],fill=14); d.line([(x+3,5),(x+1,14)],fill=1); d.line([(x+4,6),(x+6,15)],fill=3)
    if kind=='lamp': d.rectangle([7,6,8,15],fill=14); d.rectangle([5,14,10,15],fill=14); ell(d,7.5,4,3.5,3.5,2); ell(d,7,3,1.5,1.5,1)
    return im
def text(im,s,x,y,sc,cols):
    p=im.load()
    for ch in s:
        for yy,r in enumerate(F[ch]):
            for xx in range(5):
                if r>>(4-xx)&1:
                    for a in range(sc):
                        for b in range(sc): p[x+xx*sc+a,y+yy*sc+b]=cols[(yy*sc+b)*len(cols)//(7*sc)]
        x+=6*sc
TPAL=PALS[2][:13]+[(3,1,0)]+PALS[2][14:]
def title():
    im,d=new(256,192); bands(d,(4,5,6,7),(0,64,96,120),256); d.rectangle([0,168,255,191],fill=8)
    for x,h in((0,30),(18,50),(40,24),(70,40),(96,30),(118,58),(140,34),(228,44),(246,28)): d.rectangle([x,168-h,x+15,168],fill=10); d.line([(x,168-h),(x+15,168-h)],fill=11); [d.rectangle([x+4,y,x+5,y+2],fill=9) for y in range(174-h,166,10)]
    d.polygon([(178,168),(190,100),(194,72),(198,100),(210,168)],fill=0); d.line([(194,72),(210,168)],fill=11); d.line([(194,72),(178,168)],fill=11); [d.line([(190,y),(198,y)],fill=9) for y in range(104,166,12)]
    for s,x,y,sc in(("NEWT",16,14,6),("VOLTAGE",16,78,5)):
        for o in(1,2,3): text(im,s,x+o,y+o,sc,[0])
        text(im,s,x,y,sc,[15,2,2,2,9,13,13])
    m={1:0,2:1,3:2,4:13,5:2,6:13,7:11,8:10,9:1,10:7,11:5,12:14,13:3,14:13,15:11}; p=HERO[11].load(); q=im.load()
    for y in range(32):
        for x in range(24):
            if p[x,y]:
                for a in(0,1):
                    for c in(0,1): q[186+x*2+a,8+y*2+c]=m[p[x,y]]
    d.line([(236,36),(244,30),(243,40),(254,33)],fill=1,width=2); return im
MPAL=P('001','011','022','033','010','133','111','222','001','300','222','333')
NODE=[(1,3),(1,12),(8,7),(8,16),(20,7),(20,16),(27,3),(27,12)]   # tile positions of the 8 portraits
def citymap():   # the power grid: eight districts wired to the Spire
    im,d=new(256,192); d.rectangle([0,0,255,191],fill=4)
    for x in range(0,256,16): d.line([(x,16),(x,167)],fill=5)
    for y in range(16,168,16): d.line([(0,y),(255,y)],fill=5)
    for i,(c,r) in enumerate(NODE):
        x,y=c*8+16,r*8+16; tx=120 if x<128 else 136; ty=40+i%4*28+(8 if i>3 else 0)
        d.line([(x,y),(x,ty),(tx,ty)],fill=6,width=3); d.line([(x,y),(x,ty),(tx,ty)],fill=9); 
        d.rectangle([c*8-4,r*8-4,c*8+35,r*8+35],fill=0); d.rectangle([c*8-3,r*8-3,c*8+34,r*8+34],outline=7)
    d.polygon([(112,167),(121,70),(128,22),(135,70),(144,167)],fill=0); d.polygon([(114,167),(122,72),(128,28),(134,72),(142,167)],fill=10); d.line([(128,28),(122,72),(114,167)],fill=11)
    for y in range(76,164,14): d.rectangle([124,y,131,y+5],fill=9)
    d.rectangle([0,168,255,191],fill=0); d.rectangle([0,0,255,15],fill=0); return im
for _i in(6,7,8,12): ImageDraw.Draw(BACKS[_i]).rectangle([0,144,255,175],fill=0)   # pits read as pits

def cracked(st):
    im=solid(st,'body').copy(); d=ImageDraw.Draw(im); d.line([(2,0),(6,5),(4,9),(9,15)],fill=0); d.line([(6,5),(12,3),(15,6)],fill=0); d.line([(4,9),(0,11)],fill=0); d.line([(7,5),(5,9)],fill=1); return im
def scene(k):     # 256x112 story pictures
    im,d=new(256,112)
    if k==0:      # storm over the Spire
        bands(d,(4,5,6),(0,40,80),256); d.rectangle([0,112,255,112],fill=0)
        for x in range(0,256,32): ell(d,x+12,8,18,9,8); ell(d,x+26,4,14,8,10)
        d.polygon([(116,111),(126,40),(128,14),(130,40),(140,111)],fill=8); d.line([(128,14),(126,40),(116,111)],fill=11); [d.rectangle([126,y,129,y+2],fill=13) for y in range(48,108,10)]
        d.line([(170,14),(160,34),(168,36),(150,66),(133,30)],fill=1,width=2); ell(d,128,16,3,3,13)
        for x,h in((0,30),(24,44),(48,28),(72,38),(152,36),(176,50),(200,30),(224,42)): d.rectangle([x,112-h,x+20,111],fill=8); d.line([(x,112-h),(x+20,112-h)],fill=11)
    elif k==1:    # overlook: the eight dark districts
        bands(d,(4,5,6,7),(0,32,56,72),256); ell(d,200,40,18,18,15); d.rectangle([0,72,255,111],fill=8)
        for i,(x,y) in enumerate(((24,80),(60,92),(92,80),(100,100),(150,82),(166,98),(204,88),(236,98))): d.polygon([(x-12,y+4),(x,y-4),(x+12,y+4),(x,y+10)],fill=10); d.line([(x-12,y+4),(x,y-4),(x+12,y+4)],fill=11); d.rectangle([x-1,y+1,x+1,y+3],fill=9 if i%3 else 13)
        d.polygon([(124,84),(128,12),(132,84)],fill=0); d.line([(128,12),(124,84)],fill=11); d.polygon([(0,111),(0,98),(50,104),(70,111)],fill=0)
    elif k==2:    # the gate
        d.rectangle([0,0,255,111],fill=4); [d.line([(x,0),(x,111)],fill=5) for x in range(0,256,16)]
        d.polygon([(64,111),(64,40),(128,6),(192,40),(192,111)],fill=10); d.line([(64,111),(64,40),(128,6),(192,40),(192,111)],fill=11,width=2)
        d.polygon([(88,111),(88,54),(128,34),(168,54),(168,111)],fill=0); d.polygon([(112,111),(120,60),(136,60),(144,111)],fill=9); d.polygon([(122,111),(125,60),(131,60),(134,111)],fill=1); ell(d,128,24,6,5,13); ell(d,128,24,2,3,1)
        for x in(40,208): d.rectangle([x,64,x+7,111],fill=6); d.rectangle([x-2,56,x+9,63],fill=13)
    else:         # morning, lights on
        bands(d,(7,6,5,4),(0,28,56,80),256); ell(d,128,84,30,30,15); ell(d,128,84,24,24,1)
        d.polygon([(116,111),(126,40),(128,14),(130,40),(140,111)],fill=10); d.line([(128,14),(126,40),(116,111)],fill=11); [d.rectangle([126,y,129,y+3],fill=2) for y in range(48,108,10)]
        for x,h in((0,30),(24,44),(48,28),(72,38),(152,36),(176,50),(200,30),(224,42)): d.rectangle([x,112-h,x+20,111],fill=8); d.line([(x,112-h),(x+20,112-h)],fill=11); [d.rectangle([x+a,y,x+a+2,y+2],fill=2) for y in range(118-h,108,8) for a in(4,13)]
    return im
SPALS=[P('001','002','102','203','000','333','111','122','001','330','222','233'),P('101','201','310','320','001','331','112','223','001','300','222','332'),P('001','012','022','033','010','133','112','223','001','320','222','333'),P('310','321','332','233','102','331','113','223','001','300','222','331')]
HPAL=P('100','200','300','310','001','330','112','223','001','320','222','333')
def heart(eye):   # the Spire Heart: 128x112 machine hung in a void over a plain striped floor
    im,d=new(256,176); W2=128
    h,e=new(64,112)
    e.rectangle([0,0,63,9],fill=10); e.line([(0,9),(63,9)],fill=12); e.line([(0,0),(63,0)],fill=11)
    for y in(12,28,44): e.rectangle([2,y,17,y+11],fill=10); e.rectangle([2,y,17,y+1],fill=11); e.rectangle([5,y+4,14,y+8],fill=8); e.line([(6,y+6),(13,y+6)],fill=9); e.rectangle([18,y+4,27,y+7],fill=14)
    e.polygon([(26,10),(63,10),(63,111),(48,111),(26,80)],fill=6 if 0 else 10); e.line([(26,10),(26,80),(48,111)],fill=11,width=2); e.polygon([(34,16),(63,16),(63,60),(34,48)],fill=8)
    for y in range(20,48,7): e.line([(37,y),(60,y+4)],fill=5,width=2)
    e.line([(8,56),(8,96),(16,104)],fill=14,width=4); e.polygon([(8,98),(22,98),(20,111),(12,111)],fill=13); e.rectangle([40,64,42,74],fill=9); e.point([(30,20),(30,40),(30,60),(34,84)],fill=1)
    e.ellipse([36,62,91,111],fill=12); e.ellipse([39,65,88,108],fill=14); e.ellipse([44,70,83,103],fill=0)
    h2=h.transpose(Image.FLIP_LEFT_RIGHT); im.paste(h,(64,0)); im.paste(h2,(128,0))
    if eye: d.ellipse([112,75,143,101],fill=1); d.ellipse([118,78,137,98],fill=13); d.ellipse([124,82,131,94],fill=0)
    else: d.ellipse([112,75,143,101],fill=5); [d.line([(113,y),(142,y)],fill=12) for y in(82,88,94)]
    for y,c in((144,9),(145,2),(146,10),(150,12),(151,10),(158,12),(159,11),(160,10),(168,12)): d.rectangle([0,y,255,175 if y==168 else y+8],fill=c)
    d.line([(0,144),(255,144)],fill=1); return im
