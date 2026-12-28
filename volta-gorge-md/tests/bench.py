import sys,os,re;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.system('touch src/mars/main.c;make -s BENCH=1 >/dev/null 2>&1;touch src/mars/main.c')
import rom
core='/home/claude/dl/picodrive/picodrive_libretro.so'
def fps(t):
    s=f"run 40\npoke $mode 1\npoke $track {t}\npoke $scene 3\nrun 4\npress start 12\nuntil $scene 4 90\npoke $demo 2\nuntil $t 130 900\npeek @stat_frames\nuntil $t 730 3400\npeek @stat_frames\n"
    c,o=rom.run(core,s)
    if c:print(o[-300:])
    f=[int(x) for x in re.findall(r'frames = (\d+)',o)];n=int(re.findall(r'after (\d+) frames',o)[-1]);return (f[1]-f[0])*60/n
print(' '.join('%.1f'%fps(t) for t in range(6)),'fps uncapped')
os.system('make -s >/dev/null 2>&1')
