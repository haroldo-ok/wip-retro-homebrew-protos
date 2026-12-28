# Original tunes for EMBERSHELL. Notes: (name,len) in 1/16ths; compiled to byte streams.
import re
N={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
def note(s):
    if s=='-':return 0
    m=re.match(r'([a-g])([#b]?)(\d)',s);v=N[m[1]]+{'#':1,'b':-1,'':0}[m[2]]+12*int(m[3]);return v-32  # a2(33)->1
def seq(t):
    o=[]
    for w in t.split():
        a,_,l=w.partition(':');o.append((note(a),int(l or 2)))
    return o
def bass(ch,pat,): # chord roots per bar, rhythm pattern of (interval,len)
    o=[]
    for r in ch.split():
        for i,l in pat: o.append((note(r)+i if i is not None else 0,l))
    return o
def arp(ch,ivs,l=1,rep=1):
    o=[]
    for r,q in ch:
        for _ in range(rep):
            for i in ivs[q]: o.append((note(r)+i,l))
    return o
def drums(p,n): # k=kick h=hat s=snare .=rest, 1/16
    return [({'k':1,'h':2,'s':3,'.':0}[c],1) for c in p]*n
M,m='M','m'
IV={M:[0,4,7,12,7,4,7,12],m:[0,3,7,12,7,3,7,12]}
S={}
# title / D dorian fanfare
S['title']=dict(spd=7,ch=[seq('d4:4 a4:2 g4:2 f4:4 e4:2 f4:2 g4:6 a4:2 c5:4 b4:4 a4:4 d5:2 c5:2 a4:4 f4:2 g4:2 a4:8 e4:4 g4:4 '),
  arp([('d3',m),('d3',m),('g3',M),('c4',M),('d3',m),('f3',M),('a3',m),('c4',M)],{M:[0,4,7,12,7,4,7,4],m:[0,3,7,12,7,3,7,3]}),
  bass('d3 d3 g3 c3 d3 f3 a2 c3',[(0,3),(0,3),(7,2)]),drums('k.h.s.hhk.k.s.h.',4)])
# 1: icy, chiming, A minor
S['l1']=dict(spd=6,ch=[seq('e5:2 -:1 c5:1 d5:2 e5:2 a4:4 -:2 g4:2 a4:2 -:1 b4:1 c5:2 d5:2 b4:4 g4:4 f4:2 a4:2 c5:2 e5:2 d5:4 b4:2 g4:2 a4:6 e4:2 a4:4 -:4 '
   'c5:2 -:1 b4:1 a4:2 g4:2 f4:4 a4:4 g4:2 -:1 a4:1 b4:2 d5:2 e5:4 d5:4 c5:2 a4:2 f4:2 a4:2 b4:2 g#4:2 e4:2 b4:2 a4:8 -:8'),
  arp([('a3',m),('a3',m),('c4',M),('g3',M),('f3',M),('g3',M),('a3',m),('a3',m),('f3',M),('f3',M),('g3',M),('c4',M),('f3',M),('e3',M),('a3',m),('a3',m)],{M:[0,7,12,7,4,7,12,7],m:[0,7,12,7,3,7,12,7]}),
  bass('a2 a2 c3 g3 f3 g3 a2 a2 f3 f3 g3 c3 f3 e3 a2 a2',[(0,2),(None,1),(0,1),(7,2),(0,2)]),drums('k.h.s.h.k.hks.hh',8)])
# 2: foundry march, E phrygian-ish, driving
S['l2']=dict(spd=5,ch=[seq('e4:2 e4:1 g4:1 a4:2 b4:2 e5:3 d5:1 b4:4 f4:2 f4:1 a4:1 c5:2 a4:2 b4:6 -:2 e4:2 e4:1 g4:1 a4:2 b4:2 d5:2 e5:2 g5:2 e5:2 f5:2 e5:2 d5:2 c5:2 b4:4 e4:4 '
   'g4:2 b4:2 d5:4 c5:2 b4:2 a4:4 f#4:2 a4:2 c5:4 b4:2 a4:2 g4:4 e4:1 g4:1 b4:1 e5:1 d5:2 b4:2 c5:2 a4:2 f4:2 c5:2 b4:3 a4:1 g4:2 f4:2 e4:8'),
  arp([('e3',m),('e3',m),('f3',M),('e3',m),('e3',m),('g3',M),('f3',M),('e3',m),('g3',M),('a3',m),('b3',m),('e3',m),('e3',m),('f3',M),('g3',M),('e3',m)],{M:[0,0,12,0,7,0,4,7],m:[0,0,12,0,7,0,3,7]}),
  bass('e3 e3 f3 e3 e3 g3 f3 e3 g3 a2 b2 e3 e3 f3 g3 e3',[(0,1),(0,1),(12,1),(0,1),(0,1),(7,1),(12,1),(7,1)]),drums('k.hks.hkk.hks.hs',8)])
# 3: grotto, slinky G minor
S['l3']=dict(spd=7,ch=[seq('g4:3 bb4:1 d5:2 c5:2 bb4:2 a4:2 g4:4 f4:3 a4:1 c5:2 bb4:2 a4:6 -:2 eb4:3 g4:1 bb4:2 d5:2 c5:4 a4:2 f#4:2 g4:3 a4:1 bb4:2 a4:2 g4:4 -:4 '
   'd5:3 eb5:1 d5:2 bb4:2 c5:2 bb4:2 g4:4 c5:3 d5:1 c5:2 a4:2 bb4:2 a4:2 f4:4 g4:2 bb4:2 eb5:2 d5:2 c5:2 a4:2 d5:4 g4:6 d4:2 g4:4 -:4'),
  arp([('g3',m),('g3',m),('f3',M),('f3',M),('d#3',M),('d3',M),('g3',m),('g3',m),('g3',m),('c4',m),('f3',M),('a#3',M),('d#3',M),('d3',M),('g3',m),('g3',m)],{M:[12,7,4,0,7,4,0,7],m:[12,7,3,0,7,3,0,7]}),
  bass('g3 g3 f3 f3 d#3 d3 g3 g3 g3 c3 f3 a#2 d#3 d3 g3 g3',[(0,3),(12,1),(None,1),(0,1),(10,1),(12,1)]),drums('k..hs..kk.khs.h.',8)])

S['map']=dict(spd=8,ch=[seq('g4:3 a4:1 b4:2 d5:2 c5:4 a4:4 b4:3 g4:1 e4:2 g4:2 a4:6 -:2 c5:3 b4:1 a4:2 g4:2 b4:4 e4:4 a4:2 g4:2 f#4:2 a4:2 g4:6 -:2'),
  arp([('g3',M),('a3',m),('e3',m),('d3',M),('c4',M),('e3',m),('d3',M),('g3',M)],IV),bass('g3 a2 e3 d3 c3 e3 d3 g3',[(0,4),(7,2),(0,2)]),drums('k.h.h.h.k.h.hsh.',4)])
S['chase']=dict(spd=4,ch=[seq('a4:2 a4:2 c5:2 a4:2 d5:2 c5:2 a4:2 g4:2 a4:2 a4:2 c5:2 e5:2 d5:4 c5:4 f4:2 f4:2 a4:2 f4:2 c5:2 a4:2 f4:2 a4:2 g4:2 b4:2 d5:2 b4:2 e5:4 g#4:4 '
  'e5:2 c5:2 a4:2 e5:2 d5:2 c5:2 b4:2 a4:2 c5:2 a4:2 e4:2 a4:2 c5:4 e5:4 f5:2 e5:2 d5:2 c5:2 a4:2 c5:2 d5:2 f5:2 e5:4 b4:4 a4:6 -:2'),
  arp([('a3',m),('a3',m),('a3',m),('a3',m),('f3',M),('f3',M),('g3',M),('e3',M)]*2,{M:[0,7,12,7,4,7,12,7],m:[0,7,12,7,3,7,12,7]}),
  bass(' '.join(['a2','a2','a2','a2','f3','f3','g3','e3']*2),[(0,1),(0,1),(12,1),(0,1)]*2),drums('khshkhshkhshkkss',8)])
S['boss']=dict(spd=5,ch=[seq('d4:2 d4:1 f4:1 g#4:2 g4:2 f4:2 d4:2 c4:2 d4:2 d4:2 d4:1 f4:1 a4:2 g#4:2 g4:4 f4:4 a#4:2 a4:2 g4:2 f4:2 a4:4 d5:4 g4:2 a#4:2 a4:2 g4:2 c#5:4 a4:4 '
  'd5:3 c5:1 a4:2 f4:2 g4:4 d4:4 d5:3 e5:1 f5:2 d5:2 a4:8 a#4:2 d5:2 f5:2 d5:2 a4:2 d5:2 f5:2 a5:2 g5:2 e5:2 c#5:2 e5:2 d5:6 -:2'),
  arp([('d3',m),('d3',m),('d3',m),('g3',m),('a#3',M),('d3',m),('g3',m),('a3',M),('d3',m),('g3',m),('d3',m),('d3',m),('a#3',M),('d3',m),('a3',M),('d3',m)],{M:[0,12,7,12,4,12,7,12],m:[0,12,7,12,3,12,7,12]}),
  bass('d3 d3 d3 g3 a#2 d3 g3 a2 d3 g3 d3 d3 a#2 d3 a2 d3',[(0,1),(0,1),(0,1),(12,1),(0,1),(0,1),(7,1),(6,1)]),drums('kkshkhskkkshkhss',8)])
S['win']=dict(spd=6,ch=[seq('d4:1 f#4:1 a4:1 d5:3 b4:1 d5:1 e5:2 c#5:2 d5:8 -:12'),seq('a3:1 d4:1 f#4:1 a4:3 g4:1 b4:1 a4:2 a4:2 f#4:8 -:12'),seq('d3:3 d3:3 g3:2 a3:4 d3:8 -:12'),[(3,3),(1,3),(3,2),(3,1),(3,1),(3,1),(3,1),(1,20)]],loop=0)
S['over']=dict(spd=9,ch=[seq('a4:3 g4:1 f4:2 e4:2 d4:8 -:16'),seq('f4:3 e4:1 d4:2 c#4:2 a3:8 -:16'),seq('d3:4 a2:4 d3:8 -:16'),[(1,16),(0,16)]],loop=0)
def streams():
    """per tune: 4 byte strings"""
    o={}
    for k,s in S.items():
        T=[sum(l for _,l in c) for c in s['ch']];mx=max(T);o[k]=[]
        for c in s['ch']:
            assert mx%sum(l for _,l in c)==0,(k,T);b=[]
            for n,l in c:
                assert 0<=n<64 and l*s['spd']<256,(k,n);b+=[n,l*s['spd']]
            o[k].append(bytes(b+[255 if s.get('loop',1) else 254]))
    return o
PER='const unsigned int mus_per[]={0,'+','.join(str(round(3579545/(32*110*2**((n-1)/12)))) for n in range(1,64))+'};'
if __name__=='__main__': print({k:sum(map(len,v)) for k,v in streams().items()})
