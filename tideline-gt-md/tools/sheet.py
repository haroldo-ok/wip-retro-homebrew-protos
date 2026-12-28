import sys,struct,numpy as np
from PIL import Image
d=open('gen/sprites.bin','rb').read();o=0;want=[int(x) for x in sys.argv[2].split(',')];sc=[int(x) for x in sys.argv[3].split(',')] if len(sys.argv)>3 else None
im=Image.new('RGB',(1280,960),(110,150,190));x=y=4;rh=0
while True:
    s,t,v,k,w,h,ax,ay=struct.unpack_from('<8i',d,o);o+=32
    if s<0:break
    a=np.frombuffer(d,np.uint8,w*h*4,o).reshape(h,w,4);o+=w*h*4
    if (len(sys.argv)>4 and t<int(sys.argv[4])) or s not in want or (sc and k not in sc and s!=0):continue
    if s==0 and (v%4 or v>34):continue
    r=Image.fromarray(a[:,:,[2,1,0,3]].copy(),'RGBA');z=2 if w<170 else 1;r=r.resize((w*z,h*z),0)
    if x+r.width>1276:x=4;y+=rh+4;rh=0
    if y+r.height>956:break
    im.paste(r,(x,y),r);x+=r.width+6;rh=max(rh,r.height)
im.save(sys.argv[1])
