"""contact sheet: sheet.py OUT.png COLS files..."""
import sys;from PIL import Image
o,c,f=sys.argv[1],int(sys.argv[2]),sys.argv[3:];I=[Image.open(x).convert('RGB') for x in f];w,h=I[0].size;S=Image.new('RGB',(w*c,h*((len(I)+c-1)//c)))
for i,x in enumerate(I): S.paste(x,(i%c*w,i//c*h))
S.save(o)
