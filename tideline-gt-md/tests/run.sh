#!/bin/sh
# usage: tests/run.sh name frames "script"   -> shots/name_<frame>.png
cd "$(dirname "$0")/.."; rm -f shots/$1_*; HARNESS_WAV=${WAV:-/dev/null} gen/harness ${CORE:-/opt/gpgx/genesis_plus_gx_libretro.so} ${ROM:-out/rom.bin} $2 "$3" shots/$1_ 2>&1 | grep -v "^\[" | tail -${LINES_:-4}
python3 - $1 <<'P'
import glob,sys,re
from PIL import Image
f=sorted(glob.glob(f'shots/{sys.argv[1]}_*.ppm'),key=lambda s:int(re.findall(r'(\d+)\.ppm',s)[0]))[:12]
if f:
    n=len(f);c=3;o=Image.new('RGB',(c*324,-(-n//c)*228),(40,40,40))
    for i,x in enumerate(f):o.paste(Image.open(x),((i%c)*324,(i//c)*228))
    o.save(f'shots/{sys.argv[1]}.png')
P
