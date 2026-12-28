import subprocess,sys
N=float(sys.argv[2]);d={int(l.split()[0],16):int(l.split()[1])/7/N for l in open('/tmp/prof.txt')}
o=subprocess.run(['m68k-elf-objdump','-d','--no-show-raw-insn','out/release/rom.out'],capture_output=True,text=True).stdout.split('\n');cur='';acc=0;blk=[];T=float(sys.argv[3])
for l in o:
    if l.endswith('>:'):cur=l.split('<')[1][:-2]
    p=l.strip().split(':')
    if len(p)>1 and cur.startswith(sys.argv[1]):
        try:a=int(p[0],16)
        except:continue
        if d.get(a,0)>T:print(hex(a),l.strip().split('\t')[-1],round(d[a]))
