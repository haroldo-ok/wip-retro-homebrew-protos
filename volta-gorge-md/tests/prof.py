import sys,os,re,bisect,collections;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))));os.system('touch src/mars/main.c;make -s BENCH=1 >/dev/null 2>&1;touch src/mars/main.c')
import rom
core='/home/claude/dl/picodrive/picodrive_libretro.so'
t=int(sys.argv[1]) if len(sys.argv)>1 else 1
s=f"run 40\npoke $mode 1\npoke $track {t}\npoke $scene 3\nrun 4\npress start 12\nuntil $scene 4 90\npoke $demo 2\nuntil $t 130 900\nprof 1500\n"
o=rom.run(core,s)[1]
os.system('make -s >/dev/null 2>&1')
sy=sorted((v,k) for k,v in rom.sym.items() if v>=0x2000000 and not k.startswith('___') or k=='_slave_main');ad=[a for a,_ in sy]
for c in(0,1):
    C=collections.Counter();H=collections.Counter()
    for l in o.splitlines():
        if l.startswith('PC'):
            a=int(l.split()[1+c],16)&0x0fffffff;i=bisect.bisect(ad,a)-1;C[sy[i][1]]+=1;H[hex(a&~7)]+=1
    n=sum(C.values());print('master' if c==0 else 'slave',[(k,'%.0f%%'%(v*100/n)) for k,v in C.most_common(12)]);print('   hot',H.most_common(8))
