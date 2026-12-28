# every on-screen view must match an independent decode of the ROM stream (nametable + tile patterns)
import subprocess,re,struct
N=['up','down','left','right','1','2'];nm=lambda k:'+'.join(N[i] for i in range(6) if k>>i&1) or 'none'
R=open('build/boundwell.sms','rb').read();sy={l.split()[1]:int(l.split()[2],16) for l in open('build/game.noi') if l.startswith('DEF')}
D=[R[0x4000+8*i:0x4008+8*i] for i in range(2032)]
def decode(idx):
    b,l,h=R[0x8000+idx*3:0x8003+idx*3];p=b*16384+(l|h<<8)-0x8000
    m=R[p]|R[p+1]<<8;p+=2+3*bin(m).count('1');n=R[p];p+=1
    for _ in range(n):
        rows=R[p+3];p+=4
        for c in(0,1):
            k=0
            while k<rows:k+=R[p];p+=4
            assert k==rows
    cells=[];T=[];col=0
    sol=lambda c:[[c]*8]*8
    fl=lambda t,h,v:[(r[::-1] if h else r) for r in (t[::-1] if v else t)]
    while R[p]!=255:
        a=R[p];p+=1
        if a<128:
            n=a&7
            if not n:n=R[p];p+=1
            cells+=[sol(a>>3)]*n
        elif a>=0xE0:cells.append(fl(T[R[p]],a&1,a&2));p+=1
        elif a>=0xC0:
            c0=R[p]>>4;c1=c0^(R[p]&15);c2=c0^R[p+1];p+=2
            t=[[c1 if R[p+2*y]>>(7-x)&1 else c2 if R[p+2*y+1]>>(7-x)&1 else c0 for x in range(8)] for y in range(8)];p+=16;T.append(t);cells.append(t)
        else:
            i=(a&7)<<8|R[p];p+=1
            if not a&8:col=R[p];p+=1
            t=[[col>>4 if D[i][y]>>(7-x)&1 else col&15 for x in range(8)] for y in range(8)];T.append(t);cells.append(fl(t,a>>4&1,a>>5&1))
    return cells
o=['symbols build/game.noi','run 90','tap 2'];k=0
for n in range(16):
    d=open(f'build/bot{n:02d}.bin','rb').read();o+=['hold none','waituntil mode == 0 400 w1','waituntil mode == 1 400 w1']
    for j,q in enumerate(d):
        o+=['hold '+nm(q),'run 1']
        if j%23==11:o+=[f'dumpstate /tmp/d/{k:05d}','vregs'];k+=1
    o+=['waituntil cleared == 1 4 w1']
import os,shutil;shutil.rmtree('/tmp/d',ignore_errors=True);os.mkdir('/tmp/d');open('/tmp/g.txt','w').write('\n'.join(o))
out=subprocess.run(['/root/.devkitsms/bin/smstest','build/boundwell.sms','/tmp/g.txt'],capture_output=True,text=True).stdout
vr=[l for l in out.splitlines() if 'vregs' in l or 'R2' in l or 'r2' in l];print(vr[0] if vr else out[:300],k)
G=lambda s,n=1:0
geom=[(0,0),(1,0),(2,0),(3,0),(0,1),(1,1),(2,1),(3,1)]*2
bad=sk=ok=0
for i in range(k):
    s=open(f'/tmp/d/{i:05d}','rb').read();ram=s[-8192:];g=lambda n,j=0:ram[sy['_'+n]-0xC000+j]
    if g('fliphold') or g('flipping') :sk+=1;continue
    ge,mi=geom[g('lv')];lvl,h,x,z=[g('cur',j) for j in range(4)]
    for _ in range(h>>2):x,z=11-z,x
    c=decode(ge*1152+(lvl<<2|h&3)*144+z*12+x)
    nt=0x3000 if ('R2=FD' in vr[i].upper().replace(' ','') or ' FD' in vr[i].upper()) else 0x3800
    e=0
    for ci in range(704):
        w=s[nt+2*ci]|s[nt+2*ci+1]<<8;t=w&511
        P=[[sum((s[t*32+y*4+p]>>(7-xx)&1)<<p for p in range(4)) for xx in range(8)] for y in range(8)]
        if w&512:P=[r[::-1] for r in P]
        if w&1024:P=P[::-1]
        r_=ci//32*32+(31-ci%32) if mi else ci
        q=c[r_]
        if mi:q=[a[::-1] for a in q]
        e+=P!=[list(a) for a in q]
    if e:bad+=1;print('sample',i,'room',g('lv')+1,'bad cells',e) if bad<6 else 0
    else:ok+=1
print('views checked',ok+bad,'bad',bad,'skipped mid-flip',sk)
