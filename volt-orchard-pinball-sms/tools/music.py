#!/usr/bin/env python3
"""Turns music/*.txt and the sound effects below into PSGlib streams."""
import sys, re, glob, os
OUT=sys.argv[1] if len(sys.argv)>1 else 'build'
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def per(n):
    s=N[n[0]]+(1 if '#' in n else -1 if 'b' in n else 0)+12*(int(n[-1])+1)
    return max(1,min(1023,round(3579545/32/(440*2**((s-69)/12)))))
class Chip:
    def __init__(s,noise0=None): s.p=[None]*4; s.v=[None]*4; s.o=bytearray(); s.w=0
    def flush(s):
        while s.w>0: k=min(s.w,8); s.o.append(0x38+k-1); s.w-=k
    def frame(s,ch):          # ch: {c:(period|noise,vol)}
        out=bytearray()
        for c,(p,v) in ch.items():
            if p is not None and p!=s.p[c]:
                if c==3: out.append(0xE0|p)
                else:
                    old=s.p[c]; out.append(0x80|c<<5|p&15)
                    if old is None or old>>4!=p>>4: out.append(0x40|p>>4)
                s.p[c]=p
            if v!=s.v[c]: out.append(0x90|c<<5|v); s.v[c]=v
        if out: s.flush(); s.o+=out
        s.w+=1
    def end(s): s.flush(); s.o.append(0); return bytes(s.o)
def song(lead,chords,bass,drums,spd,arpvol=9,loop=True):
    """lead: one token per 16th ('.' hold, '-' rest)."""
    c=Chip(); L=lead.split(); n=len(L); note=None; age=0
    if loop: c.o.append(1)
    for i in range(n):
        if L[i]=='-': note=None
        elif L[i]!='.': note=per(L[i]); age=0
        ch=chords[(i//16)%len(chords)].split(); b=bass[(i//16)%len(bass)].split()[i%16]
        if b not in '.-': bp=per(b); ba=0
        if b=='-': bp=None
        d=drums[i%len(drums)]
        for f in range(spd):
            r={}
            if note: 
                vib=(0,1,0,-1)[(age//3)%4] if age>14 else 0
                r[0]=(note+vib,min(9,2+age//6) if age>1 else 1)
            else: r[0]=(None,15)
            r[1]=(per(ch[(i*spd+f)//3%len(ch)]),arpvol+(1 if f>spd//2 else 0))
            r[2]=(bp,min(8,2+ba//4)) if bp else (None,15)
            if d=='k': r[3]=(6,min(15,3+f*4))
            elif d=='s': r[3]=(5,min(15,3+f*2))
            elif d=='h': r[3]=(4,min(15,8+f*4))
            else: r[3]=(None,15)
            c.frame(r); age+=1; ba+=1
    return c.end()
def b8(a,b): return ' '.join([a,'.',b,'.',a,a,b,'.']*2)
def bw(a,b,e): return f'{a} . . {a} . . {b} . {a} . {a} . {b} . {e} .'
def tr(a,b): return f'{a} . {a} {a} {b} . {a} . {a} . {a} {a} {b} . {b} .'
PAT={'pump':b8,'walk':bw,'train':tr}
def stop(f,n,msg): sys.exit(f'\n*** {f}, line {n}: {msg}\n')
def readsong(f):
    opt={'speed':'7','arp':'9','loop':'yes','drums':'................'}; L=[];C_=[];B_=[]
    for n,l in enumerate(open(f),1):
        l=l.split('#')[0].strip() if not re.search(r'[A-G]#\d',l) else l.strip()      # C#5 is a note, not a comment
        if not l or l.startswith('#'): continue
        if '|' not in l:
            k,_,v=l.partition(' ')
            if k not in opt: stop(f,n,f'unknown setting "{k}"')
            opt[k]=v.strip(); continue
        p=[x.strip() for x in l.split('|')]
        if len(p)!=3: stop(f,n,'a bar needs three parts: chord | bass | melody')
        w=p[1].split()
        try: ba=PAT[w[0]](*w[1:]) if w[0] in PAT else p[1]
        except TypeError: stop(f,n,f'bass pattern "{w[0]}" has the wrong number of notes')
        for what,t in (('melody',p[2]),('bass',ba)):
            if len(t.split())!=16: stop(f,n,f'the {what} has {len(t.split())} steps, it needs 16')
        for t in (p[0]+' '+ba+' '+p[2]).split():
            if t not in '.-' and not re.fullmatch(r'[A-G][#b]?[2-7]',t): stop(f,n,f'"{t}" is not a note (try D5, Bb4 or F#5)')
        C_.append(p[0]); B_.append(ba); L.append(p[2])
    if len(opt['drums'])!=16: stop(f,1,'drums needs exactly 16 characters')
    return song(' '.join(L),C_,B_,opt['drums'],int(opt['speed']),int(opt['arp']),opt['loop']=='yes'),opt['loop']=='yes'
SONGS=[];LOOP=[]
for f in sorted(glob.glob('music/*.txt')):
    d,lp=readsong(f); SONGS.append(('MUS_'+os.path.basename(f)[:-4].upper(),d)); LOOP.append(int(lp))
def sfx(t=None,n=None):
    c=Chip(); t=t or []; n=n or []
    for i in range(max(len(t),len(n))):
        r={}
        if t: r[2]=t[i] if i<len(t) else (None,15)
        if n: r[3]=n[i] if i<len(n) else (None,15)
        c.frame(r)
    r={}
    if t: r[2]=(None,15)
    if n: r[3]=(None,15)
    c.frame(r); return c.end()
def seq(ns,k,v=1): return [(per(x),min(14,v+j)) for x in ns.split() for j in range(k)]
# (data, uses noise, uses tone)
fx=[('flip',sfx(n=[(5,6),(5,10),(4,13)])),
 ('bump',sfx([(p,1+i) for i,p in enumerate((120,170,240,330,420,520,640,760))],[(4,2),(4,5),(4,9),(4,12)])),
 ('sling',sfx([(p,2+i) for i,p in enumerate((300,220,160,120,90))],[(5,3),(5,7),(5,11)])),
 ('target',sfx(seq('E5 B5 E6',3))),
 ('lane',sfx(seq('G5 C6',5))),
 ('spin',sfx([(200,4),(150,6),(200,9)])),
 ('ramp',sfx([(500-i*16,2+(i//8)) for i in range(28)])),
 ('award',sfx(seq('C5 E5 G5 C6 E6 G6 C7',4))),
 ('launch',sfx([(700-i*40,2+i//3) for i in range(16)],[(5,4+i) for i in range(10)])),
 ('drain',sfx([(180+i*22,1+i//4) for i in range(36)])),
 ('thunder',sfx(None,[((6 if (i//3)%2 else 5),min(14,i//5)) for i in range(70)])),
 ('hole',sfx([(300+(i*60)%360,2+i//4) for i in range(30)])),
 ('nudge',sfx(None,[(6,2),(6,4),(6,8),(6,12)])),
 ('jackpot',sfx(seq('G5 C6 E6 G6 E6 G6 C7 C7 C7',4),[(5,3),(5,5),(5,8),(5,11)]*3)),
 ('extra',sfx(seq('E5 E5 G5 C6 G5 C6 E6 E6',6))),
 ('goal',sfx(seq('D5 F#5 A5 D6 A5 D6 F#6 F#6 F#6',5),[(4,4),(4,8),(4,12),(4,14),(4,15)]*6)),
 ('tick',sfx([(60,5),(60,10)])),
 ('fly',sfx(seq('A5 C#6 E6 A6',3)))]
# effects share bank 0; songs go wherever they fit
bk=[bytearray()]; h='#ifndef SND_H\n#define SND_H\n'
for a,d in fx: h+='#define sfx_%s ((void*)0x%04X)\n'%(a,0x8000+len(bk[0])); bk[0]+=d
B=[];A=[]
for k,(n,d) in enumerate(SONGS):
    assert len(d)<=16384
    for j in range(len(bk)+1):
        if j==len(bk): bk.append(bytearray())
        if len(bk[j])+len(d)<=16384: break
    B.append(j); A.append(0x8000+len(bk[j])); bk[j]+=d; h+='#define %s %d\n'%(n,k)
h+='static const unsigned char mus_loop[]={%s};\n'%','.join(map(str,LOOP))
h+='static const unsigned char mus_bank[]={%s};\nstatic const unsigned int mus_addr[]={%s};\n#endif\n'%(','.join(map(str,B)),','.join(map(str,A)))
print('sound banks',[len(x) for x in bk],{n:len(d) for n,d in SONGS})
open(OUT+'/snd.bin','wb').write(b''.join(bytes(x).ljust(16384,b'\0') for x in bk)); open(OUT+'/snd.h','w').write(h)
