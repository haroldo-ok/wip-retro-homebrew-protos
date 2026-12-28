# draws the animated 2D shots and cockpit overlays into the film
import sys;sys.path.insert(0,'tools')
import numpy as np
from art import G,SH,cockpit
from PIL import Image,ImageDraw,ImageFont
import glob
f=np.memmap('gen/frames.bin',np.uint8,'r+').reshape(-1,88,256)
fp='/usr/share/fonts/truetype/dejavu/DejaVuSerifCondensed-Bold.ttf'
import os
if not os.path.exists(fp):fp=[g for g in glob.glob('/usr/share/fonts/**/*.ttf',recursive=True) if 'Serif' in g and 'Bold' in g][0]
def word(t,h,w,gap):
    F=ImageFont.truetype(fp,90);cw=(w-gap*(len(t)-1))/len(t);o=np.zeros((h,w),bool);x=0;W=[F.getbbox(c)[2]-F.getbbox(c)[0] for c in t];k=(w-gap*(len(t)-1))/sum(W)
    for c,q in zip(t,W):
        b=F.getbbox(c);im=Image.new('L',(q,b[3]-b[1]));ImageDraw.Draw(im).text((-b[0],-b[1]),c,255,font=F);n=max(3,round(q*k))
        a=np.array(im.resize((n,h),Image.LANCZOS))>105;X=int(x);n=min(n,w-X);o[:,X:X+n]=a[:,:n];x+=q*k+gap
    return o
def put(fr,m,x,y,c): fr[y:y+m.shape[0],x:x+m.shape[1]][m]=c
for l in open('gen/meta.txt'):
    w=l.split()
    if w[0]=='art':
        p,n,ch=int(w[1]),int(w[2]),int(w[4])
        for t in range(n):
            u=t if w[3] in('wheelL','wheelR','jump','land','hit','fall','brake','brakewheel','boost','boostwheel','stuck','claw','blind') else t&~1
            if w[3]=='stuck':u=t%10
            if w[3]=='claw':u=t%16
            if w[3] not in('ships','shipslit','dawn','title','goggles','sink','claw','stuck') and u>=16:u=8+(u-8)%8
            g=G();SH[w[3]](g,u,n,ch);f[p+t]=g.out()
            if w[3]=='title':
                if t>=8:put(f[p+t],word('STORMLAMP',25,142,3),106,20,9)
                if t>=12:f[p+t][52:54,106:248]=15;put(f[p+t],word('RUN',13,58,12),190,60,14)
    if w[0]=='cock':
        for t in range(int(w[2])):
            g=G(np.array(f[int(w[1])+t]));cockpit(g,t,0);f[int(w[1])+t]=g.out()
f.flush()
