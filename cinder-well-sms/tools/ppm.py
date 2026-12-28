import sys;from PIL import Image
f=sys.argv[2:];im=[Image.open(x) for x in f];w,h=im[0].size;c=min(4,len(im));r=(len(im)+c-1)//c
o=Image.new('RGB',(c*(w+4),r*(h+4)),(90,0,90))
for i,x in enumerate(im):o.paste(x,((i%c)*(w+4),(i//c)*(h+4)))
k=2 if c<=3 else 1.5;o.resize((int(o.width*k),int(o.height*k)),Image.NEAREST if k==2 else Image.LANCZOS).save(sys.argv[1])
