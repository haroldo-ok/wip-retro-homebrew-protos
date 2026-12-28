import sys,glob
from PIL import Image
pal=[(0,0,85),(170,0,85),(0,85,170),(85,0,170),(0,85,85),(255,255,0)]+[(85,85,85)]*3+[(255,85,0),(0,255,85),(85,170,255),(255,85,255),(170,170,170),(85,85,85),(0,0,170)]
fs=sorted(glob.glob('build/v*.idx'));n=len(fs);S=Image.new('RGB',(256*4,176*((n+3)//4)))
for i,f in enumerate(fs):
    im=Image.frombytes('P',(256,176),open(f,'rb').read());im.putpalette(sum(map(list,pal),[]));S.paste(im.convert('RGB'),(256*(i%4),176*(i//4)))
S.save('shots/peek.png')
