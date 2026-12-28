import sys
from PIL import Image
f=sys.argv[2:]; n=min(4,len(f)); o=Image.new('RGB',(n*400,((len(f)+n-1)//n)*300))
for i,p in enumerate(f): o.paste(Image.open(p).convert('RGB').resize((396,297),0),(i%n*400,i//n*300))
o.save(sys.argv[1])
