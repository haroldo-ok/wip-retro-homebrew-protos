import sys;from PIL import Image
im=[Image.open(f) for f in sys.argv[2:]];W,H=im[0].size;c=4;r=-(-len(im)//c);o=Image.new('RGB',(W*c,H*r))
for i,x in enumerate(im):o.paste(x,(i%c*W,i//c*H))
o.resize((o.width*3//2,o.height*3//2),0).save(sys.argv[1])
