import sys,os
from PIL import Image
import numpy as np
fs=sys.argv[2:];S=Image.new('RGB',(972,228*-(-len(fs)//3)))
for i,n in enumerate(fs):
    f='tests/out/%s.ppm'%n
    if os.path.exists(f):S.paste(Image.open(f),(i%3*324,i//3*228))
S.save(sys.argv[1])
