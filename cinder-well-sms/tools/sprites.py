"""Companions: render, shrink to 24x24, fit to the UI palette -> build/sprites.bin (16 frames of 9 tiles, column by column)"""
import subprocess,numpy as np,re
from PIL import Image
pal=[int(x) for x in re.search(r'ui_pal\[16\]=\{([^}]*)\}',open('src/ui_data.h').read())[1].split(',')]
RGB=np.array([[(c>>(2*k)&3)*85 for k in range(3)] for c in pal],float)
def shots(s,c,n,box):
    subprocess.check_call(['build/render',s,c,str(n),'/tmp/spr.raw'])
    a=np.fromfile('/tmp/spr.raw',np.uint8).reshape(-1,112,256,3);o=[]
    for f in a:
        im=Image.fromarray(f).crop(box).resize((24,24),Image.BOX);v=np.array(im).astype(float)
        lum=v.max(2);v=np.clip((v-128)*1.15+140,0,255)
        use=[2,3,6,7,8,9,10,11,12,13,14,15]
        q=np.array(use)[((v[:,:,None]-RGB[use][None,None])**2*[1,1.3,.8]).sum(3).argmin(2)]
        on=lum>62;q[~on]=0
        raw=np.array(im).astype(float)
        if s=='stam':
            blue=on&(raw[:,:,2]>raw[:,:,0]*1.3);q[blue]=np.where(lum[blue]<95,1,np.where(lum[blue]<205,8,12))
        else:
            from scipy.ndimage import binary_erosion as E,uniform_filter
            i1=E(on);i2=E(i1);rows=np.arange(24)[:,None]*np.ones((1,24))
            q[on]=9;q[on&(rows>17)]=10;q[i1]=np.where(rows[i1]>19,10,9);q[i2]=15
            eye=i2&(lum<215)&(rows>13)&(rows<19);q[eye]=1
        d=np.zeros_like(on);d[1:]|=on[:-1];d[:-1]|=on[1:];d[:,1:]|=on[:,:-1];d[:,:-1]|=on[:,1:]
        q[d&~on]=1;q=np.where(on&(lum<80)&(s=='stam'),1,q)
        o.append(q)
    return o
F=shots('swisp','idle',8,(86,10,170,94))+shots('stam','idle',4,(108,12,192,96))+shots('stam','act',4,(108,12,192,96))
b=bytearray()
for q in F:
    for x in range(0,24,8):
        for y in range(0,24,8):
            t=q[y:y+8,x:x+8]
            for r in t:
                for p in range(4):b.append(int(''.join(str(int(v)>>p&1) for v in r),2))
open('build/sprites.bin','wb').write(b);print('sprites',len(b))
P=RGB.astype(np.uint8).copy();P[0]=[70,40,60]
Image.fromarray(P[np.concatenate([np.concatenate(F[:8],1),np.concatenate(F[8:],1)])]).resize((1536,384),0).save('/tmp/spr.png')
