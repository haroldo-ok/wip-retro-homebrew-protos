import re,sys
from PIL import Image
t=open('src/gfx.c').read()+open('src/bank2.c').read()
def arr(n): return [int(x) for x in re.search(n+r'\[\d+\]=\{(.*?)\}',t).group(1).split(',')]
pc=lambda v:tuple(((v>>s)&3)*85 for s in(0,2,4))
bg=arr('pal_bg');sp=arr('pal_spr')
def tile(im,d,o,x,y,pal,tr=False):
    for j in range(8):
        b=d[o+j*4:o+j*4+4]
        for i in range(8):
            c=sum(((b[p]>>(7-i))&1)<<p for p in range(4))
            if not(tr and c==0): im.putpixel((x+i,y+j),pc(pal[c]))
im=Image.new('RGB',(256,200),(60,60,80))
s=arr('spr_gfx')+arr('boss_gfx')
for k in range(len(s)//64):
    x=(k%30)*8+(k%30)//2*1;y=(k//30)*20
    tile(im,s,k*64,x,y,sp,True);tile(im,s,k*64+32,x,y+8,sp,True)
f=arr('far_gfx');m=arr('mid_gfx');d=arr('deck_gfx')
for t_ in range(4):
    P=bg[t_*16:t_*16+16]
    for c in range(4):
        for r in range(8):
            for q in((c,)+((7-c),)):
                pass
            tile(im,f,t_*512+c*128+(r%4)*32,t_*64+c*8,85+r*8,P)
            if c<2: tile(im,m,t_*256+c*128+(r%4)*32,t_*64+34+c*8,85+r*8,P)
    for k in range(23): tile(im,d,k*32,t_*64+(k%7)*8,152+(k//7)*9,P)
im.resize((1024,800),0).save('shots/sheet.png')
