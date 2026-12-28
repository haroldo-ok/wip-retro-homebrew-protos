import sys,os,subprocess;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from rom import run
core='/home/claude/dl/picodrive/picodrive_libretro.so'
def rec(n,pre,body):c,o=run(core,pre+f"video {n}\naudio {n}\n"+body+"video off\naudio off\n");print(n,c);return n
# the Expansion: menus, each new course with its craft, the ghost, survival, a cup unlock
T=lambda t,c,m=1:f"run 62\npoke $unlock 31\npoke $mode {m}\npoke $track {t}\npoke $craft {c}\npoke $scene 3\nrun 30\n"
P=[rec('v0',"run 62\npoke $unlock 31\n","run 150\npress start 6\nrun 50\npress down 6\nrun 30\npress right 6\nrun 40\npress left 6\nrun 30\npress start 6\nrun 50\npress left 6\nrun 80\npress left 6\nrun 80\npress left 6\nrun 80\npress start 6\nrun 40\npress left 6\nrun 70\npress left 6\nrun 70\npress left 6\nrun 90\n")]
for t,c in((3,3),(4,5),(5,4)):P.append(rec('v%d'%t,T(t,c),"run 70\npress start 6\nuntil $scene 4 60\npoke $demo 2\nuntil $t 800 2500\n"))
P.append(rec('v6',T(3,4,2)+"press start 6\nuntil $scene 4 60\npoke $demo 2\nuntil $lap 2 4000\nuntil $lapt 330 1000\n","until $lap 3 2000\nrun 150\n"))
P.append(rec('v7',T(4,1,3)+"press start 6\nuntil $scene 4 60\npoke $demo 2\nuntil $lap 4 6000\n","run 420\npoke $demo 0\npoke $hull 1\nuntil $scene 5 4000\nrun 170\n"))
P.append(rec('v8',"run 62\npoke $unlock 9\npoke $mode 0\npoke $cupid 1\npoke $round 2\npoke $track 5\npoke $craft 3\npoke $scene 3\nrun 4\npress start 6\nuntil $scene 4 60\npoke $demo 2\nuntil $lap 3 6000\nuntil $lapt 640 2000\n","until $scene 5 2000\nrun 130\npress start 6\nrun 130\npress start 6\nrun 210\n"))
L=[]
for n in P:
    d=float(subprocess.check_output(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',f'tests/out/{n}.mkv']));L.append(d);print(n,d,os.path.getsize(f'tests/out/{n}.raw')/4/44100)
a=[];fc=''
for i,n in enumerate(P):
    a+=['-i',f'tests/out/{n}.mkv','-f','s16le','-ar','44100','-ac','2','-i',f'tests/out/{n}.raw'];d=L[i]
    fc+=f'[{2*i}:v]scale=1280:896:flags=neighbor,fade=in:0:15,fade=out:st={d-.3:.2f}:d=0.3,format=yuv420p[v{i}];[{2*i+1}:a]apad,atrim=0:{d},afade=in:d=0.1,afade=out:st={d-.4:.2f}:d=0.4,volume=1.2[a{i}];'
fc+=''.join(f'[v{i}][a{i}]' for i in range(len(P)))+f'concat=n={len(P)}:v=1:a=1[v][a]'
subprocess.check_call(['ffmpeg','-v','error','-y']+a+['-filter_complex',fc,'-map','[v]','-map','[a]','-c:v','libx264','-preset','fast','-crf','19','-c:a','aac','-b:a','192k','-movflags','+faststart','/home/claude/volta_gorge_32x_expansion.mp4'])
