import sys;sys.path.insert(0,'tools')
from models import *
SPIN=[math.pi*k/4+.2 for k in range(4)]      # two-blade rotors: four steps make half a turn
def shadow():
    a=craft(.6).draw(16,16,.5,R90,outline=False);return (a>0).astype(np.uint8)
def player():
    fr=[]
    for roll in(-.45,0,.45):
        for ph in SPIN:fr.append(craft(ph).draw(32,32,1.02,R90-.12,roll))
    for i in range(6):
        p=R90+(math.radians(14)-R90)*((i+1)/7)
        for ph in SPIN:fr.append(craft(ph).draw(32,32,1.02,p))
    for roll in(-.5,-.25,0,.25,.5):
        for ph in SPIN:fr.append(craft(ph).draw(32,32,1.02,math.radians(14),roll,cy=1))
    return fr
def px(rows):
    a=np.array([[int(c,16) for c in r.ljust(8,'0')] for r in rows],np.uint8);o=np.zeros((16,8),np.uint8);o[:len(a)]=a;return o
def common():
    o=[]
    for d in range(10):
        g=glyph(str(d));im=np.zeros((16,8),np.uint8)
        im[2:9,2:7][g>0]=1;im[1:8,1:6][g>0]=4;o.append(im)
    m=craft(.6);o.append(np.concatenate([m.draw(8,8,.4,R90,S=8,outline=False),np.zeros((8,8),np.uint8)]))
    o.append(px(['11111110','17777761','17888761','17777761','11111110']))
    o.append(px(['0d0000d0','4d0004d0','4d0004d0','dd000dd0','de000de0','de000de0','0e0000e0','0e0000e0']))
    o.append(px(['01111110','1dddddd1','1dbbbbd1','1db44bd1','1db44bd1','1dbbbbd1','1dddddd1','01111110']))
    o.append(px(['00000000','00000000','00011000','001dd100','001dd100','00011000']))
    o.append(px(['00044000','00044000','000bb000','000bb000','00044000','00044000','00244200','0b2442b0','0b0dd0b0','000de000','000dd000','000ee000','0000e000']))
    for k in range(4):o.append(boom(k,7.8).draw(16,16,1,R90,outline=False))
    return o
RAIN=np.zeros((16,8),np.uint8)
for _y in range(14):RAIN[_y,6-_y//3]=3 if _y%5 else 4
def extra():
    """bomb, second enemy-shot frame, warning mark, speed arrow"""
    b=M();b.lathe([(-4,.4),(-2,2.2),(2,2.2),(4,.6)],(0,0,0),'y',DARK,8);b.box(-3,3,-4,-2.6,-.4,.4,ORG)
    return [np.concatenate([b.draw(8,8,.9,R90,S=8),np.zeros((8,8),np.uint8)]),
      px(['01111110','1bbbbbb1','1b4444b1','1b4444b1','1b4444b1','1b4444b1','1bbbbbb1','01111110']),
      px(['01111100','01ddd100','01ddd100','01ddd100','01ddd100','01ddd100','011d1100','01111100','01ddd100','01ddd100','01111100']),
      px(['00010000','001d1000','01ddd100','1ddddd10','11ede110','01eee100','01111100'])]
def pickup(p):
    a=pod(p).draw(16,16,1.2,R90);return a
def top():
    return [drone(0).draw(16,16,1,R90),drone(R90/3*1.5).draw(16,16,1,R90),dart().draw(16,16,.86,R90),skiff().draw(16,32,1.2,R90-.2),
      turret(0).draw(16,16,1,R90-.2),turret(1).draw(16,16,1,R90-.2),wreck().draw(16,16,1,R90),core(0).draw(16,16,1,R90-.2),core(1).draw(16,16,1,R90-.2),core(2).draw(16,16,1,R90-.2),pod().draw(16,16,1.2,R90),shadow(),pickup(1),bomber().draw(32,32,1.02,R90-.1),boom(1,15).draw(32,32,1,R90,outline=False),px(['00000000','00033000','00323200','03e22300','00e23000','00030000']),px(['11111110','1eeeee10','1ddddd10','1eeeee10','11111110'])]
def chase():
    o=[]
    for f in(lambda:drone(.4),dart):
        for w,h,sc in((32,32,1.8),(24,32,1.3),(16,16,.9),(8,16,.44)):
            o.append(f().draw(w,h,sc,math.radians(16),S=6,outline=w>8))
    o.append(boom(1,15).draw(32,32,1,.5,outline=False))
    P=math.radians(18)
    o+=[tank().draw(16,16,1,P,cy=4),tank().draw(8,16,.5,P,S=8,cy=2,outline=False),wallgun().draw(16,16,1,P,cy=5),wallgun().draw(8,16,.5,P,S=8,cy=2,outline=False)];return o
if __name__=='__main__':
    from PIL import Image
    P=np.array(SP,np.uint8)*85;P[0]=(60,110,170)
    A=player()+common()+extra()+top()+chase();im=np.zeros((8*34,17*34),np.uint8)
    for i,a in enumerate(A):
        y,x=divmod(i,17);im[y*34:y*34+a.shape[0],x*34:x*34+a.shape[1]]=a
    Image.fromarray(P[im]).resize((17*34*3,8*34*3),0).save('prev/spr.png')
    print('extra',sum(a.size//64 for a in extra()),len(player()),sum(a.size//64 for a in common()),sum(a.size//64 for a in top()),sum(a.size//64 for a in chase()))
