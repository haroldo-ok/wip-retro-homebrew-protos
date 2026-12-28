import sys,numpy as np
from PIL import Image
sys.path.insert(0,'tools');from tpal import tpal
def pal(i):
    o=np.frombuffer(open(f'gen/opal{i}.bin','rb').read(),np.uint8).reshape(16,3);p=np.vstack([np.array(tpal(i)),o]).astype(int);p[0]=p[16]=(3,5,7);return (p*36).astype(np.uint8)
if __name__=='__main__':   # dv.py file-prefix stage:frame ...
    c=3;L=sys.argv[2:];O=Image.new('RGB',(c*356,-(-len(L)//c)*228))
    for k,a in enumerate(L):
        s,f=map(int,a.split(':'));d=np.fromfile(f'gen/{sys.argv[1]}{s}.idx',np.uint8,352*224,offset=f*352*224).reshape(224,352);O.paste(Image.fromarray(pal(s)[d]),(k%c*356,k//c*228))
    O.save('shots/v.png')
