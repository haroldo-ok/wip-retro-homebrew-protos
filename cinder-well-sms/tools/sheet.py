import sys,subprocess,numpy as np
from PIL import Image
# sheet.py out.png set:clip:n:frame ...
ims=[];ps=[]
for i,a in enumerate(sys.argv[2:]):
    s,c,n,f=a.split(':');ps.append((subprocess.Popen(['build/render',s,c,n,f'/tmp/s{i}.raw',f]),i))
    if len(ps)%2==0:ps[-1][0].wait()
for p,i in ps:p.wait();ims.append(np.fromfile(f'/tmp/s{i}.raw',np.uint8).reshape(112,256,3))
while len(ims)%3:ims.append(ims[0]*0)
rows=[np.concatenate(ims[k:k+3],1) for k in range(0,len(ims),3)]
im=Image.fromarray(np.concatenate(rows,0));im.resize((im.width*2,im.height*2),0).save(sys.argv[1])
