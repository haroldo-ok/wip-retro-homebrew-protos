import sys
from PIL import Image
o=sys.argv[1];f=sys.argv[2:];S=Image.new('RGB',(256*4,192*((len(f)+3)//4)))
for i,n in enumerate(f):S.paste(Image.open(n),((i%4)*256,i//4*192))
S.save(o)
