"""Packs the eleven VGM tunes for the 68000 player.
Frame record: h&0x80 -> (h&0x7F) silent frames; else bits 0 port-1 writes, 1 port-0 writes, 2 PSG writes, 3 drum; each write list has a count byte."""
import struct,sys,os
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
T='title sector1 sector2 sector3 sector4 sector5 sector6 boss ending clear over'.split();out=[]
for n in T:
    d=open(f'res/music/{n}.vgm','rb').read();p=0x34+struct.unpack_from('<I',d,0x34)[0];lp=struct.unpack_from('<I',d,0x1C)[0];lp=lp+0x1C if lp else -1
    b=bytearray();loop=-1;a0=[];a1=[];ps=[];dr=0;idle=0;hold=None
    def flush():
        global idle
        while idle: k=min(idle,127);b.append(0x80|k);idle-=k
    while True:
        if p==lp: flush();loop=len(b)
        c=d[p]
        if c==0x67: p+=7+struct.unpack_from('<I',d,p+3)[0];continue
        if c==0x66: break
        if c==0x52:
            if d[p+1]!=0x2B: a0+=[d[p+1],d[p+2]]
            p+=3
        elif c==0x53: a1+=[d[p+1],d[p+2]];p+=3
        elif c==0x50: ps.append(d[p+1]);p+=2
        elif c==0x95: dr=1+d[p+2]+256*d[p+3];p+=5
        elif c in(0x90,0x91): p+=5
        elif c==0x92: p+=6
        elif c==0x62:
            p+=1;h=(1 if a1 else 0)|(2 if a0 else 0)|(4 if ps else 0)|(8 if dr else 0)
            if not h: idle+=1
            else:
                flush();b.append(h)
                if a1: b.append(len(a1)//2);b+=bytes(a1)
                if a0: b.append(len(a0)//2);b+=bytes(a0)
                if ps: b.append(len(ps));b+=bytes(ps)
                if dr: b.append(dr)
            a0=[];a1=[];ps=[];dr=0
        else: raise SystemExit(hex(c))
    flush();b.append(0);out.append((bytes(b),loop));print(n,len(b),loop)
h=bytearray();o=8*len(T);body=bytearray()
for b,l in out: h+=struct.pack('>Ii',o+len(body),l);body+=b
open('res/music.bin','wb').write(h+body);print('music',(len(h)+len(body))//1024,'KB')
