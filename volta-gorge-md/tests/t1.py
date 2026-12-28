import sys,os;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from rom import run
core='/home/claude/dl/picodrive/picodrive_libretro.so'
for t in(1,2):
    s="run 40\npress start 4\nrun 10\npress down 4\nrun 10\npress start 4\nrun 10\npress start 4\nrun 10\n"+"press right 4\nrun 10\n"*t+f"run 10\nshot k{t}a\npress start 4\nuntil $scene 4 60\npoke $demo 2\nuntil $t 200 900\nshot k{t}b\nuntil $t 420 900\nshot k{t}c\npeek @npoly\n"
    print(run(core,s)[1].splitlines()[-1])
