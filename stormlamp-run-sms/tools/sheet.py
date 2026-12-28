import sys,numpy as np
from PIL import Image
sys.path.insert(0,'tools')
from palettes import PAL,palof
f=np.memmap('gen/frames.bin',np.uint8,'r').reshape(-1,88,256)
def rgb(i):
    p=np.array([[(c&3)*85,((c>>2)&3)*85,((c>>4)&3)*85] for c in PAL[palof(i)]],np.uint8);return p[f[i]]
ids=[int(x) for x in sys.argv[2:]];c=3;r=(len(ids)+c-1)//c
im=np.zeros((r*92,c*260,3),np.uint8)
for k,i in enumerate(ids): im[k//c*92:k//c*92+88,k%c*260:k%c*260+256]=rgb(i)
Image.fromarray(im).resize((c*520,r*184),0).save(sys.argv[1])
