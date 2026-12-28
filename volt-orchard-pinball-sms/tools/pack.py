#!/usr/bin/env python3
"""Collects all data banks, stores identical ones once, and writes data.bin + banks.h."""
import sys, glob
OUT=sys.argv[1]; LIMIT=63                 # banks of 16 KB: 63 keeps the ROM below 1 MB
rd=lambda f:open(f,'rb').read()
data=[]; where={}
def add(b):
    if b not in where: where[b]=2+len(data); data.append(b)
    return where[b]
split=lambda d:[d[i:i+16384] for i in range(0,len(d),16384)]
def run(bs):                              # banks that must stay next to each other
    n=2+len(data); data.extend(bs); return n
T=[split(rd(OUT+'/table%02d.bin'%(i+1))) for i in range(int(sys.argv[2]))]
# Collision maps are cut into 64x64 chunks. Equal chunks (empty areas, the shared lower half) are
# stored once; four sit side by side in a bank, so a chunk is a bank number and a column 0/64/128/192.
ch={}; order=[]
def chunk(bank,s):
    c=b''.join(bank[r*256+s*64:r*256+s*64+64] for r in range(64))
    if c not in ch: ch[c]=len(order); order.append(c)
    return ch[c]
maps=[[[chunk(t[p*7+b],s) for b in range(7) for s in range(3)] for p in (0,1)] for t in T]
first=2+len(data)
for i in range(0,len(order),4):
    q=order[i:i+4]+[bytes(4096)]*4; data.append(b''.join(q[s][r*64:r*64+64] for r in range(64) for s in range(4)))
tiles=[];title=[];dat=[]
for t in T: tiles.append(run(t[14:16])); title.append(add(t[16])); dat.append(add(t[17]))
flip=run(split(rd(OUT+'/flip.bin'))); snd=run(split(rd(OUT+'/snd.bin')))
total=2+len(data)
if total>LIMIT: sys.exit('*** the ROM would need %d banks, the limit is %d (just under 1 MB)'%(total,LIMIT))
row=lambda l:'{'+','.join(map(str,l))+'}'
h='#define BANK_FLIP %d\n#define BANK_SND %d\n'%(flip,snd)
for n,p in (('obj',0),('ang',1)):
    h+='static const unsigned char bk_%s[][21]=%s, col_%s[][21]=%s;\n'%(n,row([row([first+c//4 for c in m[p]]) for m in maps]),n,row([row([c%4*64 for c in m[p]]) for m in maps]))
for n,l in (('tiles',tiles),('title',title),('data',dat)): h+='static const unsigned char bk_%s[]=%s;\n'%(n,row(l))
open(OUT+'/banks.h','w').write(h); open(OUT+'/data.bin','wb').write(b''.join(data))
print('ROM will be %d KB of the %d KB limit (%d of %d collision chunks are shared)'%(total*16,LIMIT*16,len(T)*42-len(order),len(T)*42))
