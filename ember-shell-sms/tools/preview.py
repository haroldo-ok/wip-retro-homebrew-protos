import sys,time,numpy as np
from PIL import Image
from levels import *;from mesh import render
rows=[]
for i in range(3):
    t=time.time();m,c=BUILD[i]();p,o=m.bake(c['sun'],c['sunc'],c['amb'],32,3.);print(i,len(p)//3,len(m.lights),time.time()-t)
    cp=campath(LV[i]);ims=[]
    for k in(5,60,130,205):
        im=render(p,o,cp[k],F,128,HOR,PW,PH,3,c['sky'],c['fog'],c['f0'],c['f1'],40)[...,:3];ims.append(im)
    rows.append(np.concatenate(ims,1));print(time.time()-t)
Image.fromarray((np.clip(np.concatenate(rows),0,1)*255).astype('uint8')).save('shots/prev.png')
