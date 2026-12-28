# /tmp/rec/full.raw + full.wav -> out/stormlamp_run_gameplay.mp4
import numpy as np,subprocess
R=256*192+4;a=np.memmap('/tmp/rec/full.raw',np.uint8,'r').reshape(-1,R)
L=np.array([[(c&3)*85,(c>>2&3)*85,(c>>4&3)*85] for c in range(64)],np.uint8)
p=subprocess.Popen('ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 256x192 -r 29.961371 -i - -i /tmp/rec/full.wav -vf scale=1280:960:flags=neighbor,format=yuv420p -c:v libx264 -preset veryfast -crf 18 -c:a aac -b:a 160k -shortest -movflags +faststart out/tmp_gp.mp4'.split(),stdin=subprocess.PIPE)
for i in range(0,len(a),64):p.stdin.write(L[a[i:i+64,:256*192]].tobytes())
p.stdin.close();assert p.wait()==0
import os;os.replace('out/tmp_gp.mp4','out/stormlamp_run_gameplay.mp4')
