import sys;sys.path.insert(0,'tools')
from world import *;from models import *
def title():
    """title picture: extruded polygon logo + large craft over the harbour canyon"""
    w=World(0);bg,_=w.frame(74);bg=bg.copy()
    # logo as polygon boxes seen from slightly below
    q=[];c=[]
    def box(x0,x1,z0,z1,y0,y1,f,s,u):
        for a,k in(((x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1)),f),(((x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0)),u),(((x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)),s),(((x0,y0,z0),(x0,y1,z0),(x0,y1,z1),(x0,y0,z1)),s),(((x1,y0,z0),(x1,y1,z0),(x1,y1,z1),(x1,y0,z1)),s):q.append(a);c.append(k)
    for t,z,sz,cf in(("MONSOON",60,5,15),("LANCE",14,5,9)):
        x=-(len(t)*6-1)*sz/2
        for ch in t:
            g=glyph(ch)
            for r in range(7):
                for k in range(5):
                    if g[r,k]:box(x+k*sz,x+k*sz+sz,z+(6-r)*sz,z+(7-r)*sz,0,14,cf,13 if cf==15 else 10,11)
            x+=6*sz
    o,z=rast(q,c,[0,0,40,math.radians(-9),0,330,370,128,66,20,0,0,0,0,0],bg=255)
    m=o!=255;e=np.zeros_like(m)
    for dy,dx in((1,0),(-1,0),(0,1),(0,-1),(1,1)):e|=np.roll(np.roll(m,dy,0),dx,1)
    bg[e&~m]=0;bg[m]=o[m]
    cr=craft(.5).draw(96,72,3.6,math.radians(24),-.22,.25,S=4)
    mp=np.array([0,0,8,10,9,11,5,14,9,13,13,12,12,15,12,14]);s=cr>0;reg=bg[108:180,80:176];reg[s]=mp[cr[s]]
    bg[176:192]=0
    def text(t,x,y,col):
        for ch in t:
            if ch!=' ':g=glyph(ch);bg[y:y+7,x:x+5][g>0]=col
            x+=8
    text("PRESS BUTTON 1",72,181,9)
    return bg
if __name__=='__main__':
    from PIL import Image;t=title();Image.fromarray(show(t,0)).resize((768,576),0).save('prev/title.png');print(len(np.unique(t.reshape(24,8,32,8).transpose(0,2,1,3).reshape(768,64),axis=0)))
