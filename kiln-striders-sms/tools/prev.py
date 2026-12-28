import sys;sys.path.insert(0,'tools')
from mechs import *;from PIL import Image
P=RAMP_P=[[1,2,3],[2,3,4,5],[6,7,7,8],[12,12,14],[14,14]]
pal=[0x000,0x000,0x111,0x222,0x323,0x333,0x012,0x023,0x233,0x200,0x310,0x321,0x320,0x320,0x330,0x310]
C=np.array([[(c>>8)*85,((c>>4)&15)*85,(c&15)*85] for c in pal],np.uint8);C[0]=(90,110,100)
rows=[]
for k in range(5):
    r=[]
    for p in POSES:r.append(sprite(mech(k,p),0,.22,16.3,P))
    for y in(3,5,8):r.append(sprite(mech(k,'idle'),y*np.pi/8,.18,14.5,P))
    rows.append(np.hstack(r))
Image.fromarray(C[np.vstack(rows)]).resize((64*14*2,800),0).save('shots/mechs5.png')
