import sys
from PIL import Image
f=sys.argv[2:];ims=[Image.open(x).convert('RGB') for x in f];w,h=ims[0].size
o=Image.new('RGB',(3*(w*2+6),((len(f)+2)//3)*(h*2+6)))
for i,m in enumerate(ims): o.paste(m.resize((w*2,h*2),0),((i%3)*(w*2+6),(i//3)*(h*2+6)))
o.save(sys.argv[1])
