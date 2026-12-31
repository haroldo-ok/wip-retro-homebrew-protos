# original tunes + sfx -> PSGlib stream
import math
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def per(n): # note string like C#4
    if n is None: return None
    k=N[n[0]]; i=1
    if n[1]=='#': k+=1;i=2
    if n[1]=='b': k-=1;i=2
    m=k+12*(int(n[i:])+1); f=440*2**((m-69)/12); return max(1,min(1023,round(3579545/(32*f))))
def song(ch,frames,loop=True):
    """ch: 4 lists of (frame->(period,vol))"""
    out=[1] if loop else []; last=[None]*4; lv=[None]*4; pend=0
    for t in range(frames):
        ev=[]
        for c in range(4):
            p,v=ch[c](t)
            if v is None: v=15
            if p is not None and p!=last[c] and v<15:
                if c<3: ev+=[0x80|c<<5|(p&15),0x40|p>>4]
                else: ev+=[0xE0|p]
                last[c]=p
            if v!=lv[c]: ev.append(0x90|c<<5|v); lv[c]=v
        if ev and t>0:
            while pend>8: out.append(0x38|7);pend-=8
            out.append(0x38|(pend-1)); pend=0
        out+=ev; pend+=1
    while pend>8: out.append(0x38|7);pend-=8
    out.append(0x38|(pend-1)); out.append(0)
    return out
def track(notes,step,env,vib=0):
    # notes: list of (note,len steps)
    seq=[];t=0
    for n,l in notes: seq.append((t,l*step,per(n)));t+=l*step
    tot=t
    def f(t):
        t%=tot
        for s,l,p in seq:
            if s<=t<s+l:
                if p is None: return None,15
                k=t-s; v=env(k,l); 
                if vib and k>14: p=p+round(vib*math.sin((k)*.55))
                return p,v
    return f,tot
pluck=lambda b,r:(lambda k,l:min(15,b+k//r))
pad=lambda b:(lambda k,l:min(15,b+(2 if k<3 else 0)+(max(0,k-l+7))))
def arp(chords,per_chord,pat):
    o=[]
    for c in chords:
        for i in range(per_chord): o.append((c[pat[i%len(pat)]],1))
    return o
# title: broad D-minor / Bb / F / C theme, 6 frames per step, 16 steps per chord
S=7
ch=[['D4','F4','A4','D5'],['A#3','D4','F4','A#4'],['F3','A3','C4','F4'],['C4','E4','G4','C5'],['G3','A#3','D4','G4'],['D4','F4','A4','D5'],['A#3','D4','G4','A#4'],['A3','C#4','E4','A4']]
A,_=track(arp(ch,16,[0,2,3,2,1,2,3,2]),S,pluck(6,4))
bass=[]
for r in ['D2','A#2','F2','C2','G2','D2','G2','A2']: 
    r=r[:-1]+str(int(r[-1])+1); bass+=[(r,3),(r,3),(r,2),(None,1),(r,3),(r,2),(r,2)]
B,_=track(bass,S,pluck(3,6))
mel=[('A4',6),('D5',4),('E5',2),('F5',4), ('D5',10),('C5',2),('A#4',4), ('A4',8),('F4',4),('A4',4), ('G4',12),('A4',2),('A#4',2),
     ('A#4',6),('D5',4),('G5',6), ('F5',8),('E5',4),('D5',4), ('D5',6),('E5',2),('D5',4),('A#4',4), ('C#5',6),('E5',4),('A5',6)]
M,T=track(mel,S,pad(3),2)
def hat(t):
    s=(t//S)%8; k=t%S
    if s in(0,): return 6,min(15,5+k*2)
    if s==4: return 5,min(15,6+k*2)
    if s in(2,6,7): return 4,min(15,9+k*3)
    return None,15
title=song([M,A,B,hat],T)
# docked: warm slow 5/8-ish lilt in G major
S2=8
c2=[['G3','B3','D4','F#4'],['E3','G3','B3','D4'],['C4','E4','G4','B4'],['D4','F#4','A4','C5']]
A2,T2=track(arp(c2*2,12,[0,1,2,3,2,1]),S2,pluck(7,5))
B2,_=track([(n,k) for r in ['G2','E2','C3','D3']*2 for n,k in((r[0]+str(int(r[1])+1 if r[1]=='2' else r[1]),6),(r[0]+'3',6))],S2,pluck(4,8))
M2,_=track([('D5',9),('B4',3),('G4',9),('A4',3),('B4',6),('E5',6),('F#5',9),('D5',3),('G5',9),('F#5',3),('E5',9),('D5',3),('E5',6),('C5',6),('D5',12)],S2,pad(5),1)
dock=song([M2,A2,B2,lambda t:(None,15)],T2)
# flight: sparse ambient pulse
S3=9
c3=[['E3','B3','E4','G4'],['C4','G4','B4','E5'],['A3','E4','G4','C5'],['B3','F#4','A4','D5']]
A3,T3=track(arp(c3,16,[0,1,2,3,1,2,3,2]),S3,pluck(9,3))
M3,_=track([('B4',12),(None,4),('G4',12),(None,4),('E4',8),('G4',4),(None,4),('F#4',12),(None,4)],S3,pad(8),1)
flight=song([M3,A3,lambda t:(None,15),lambda t:(None,15)],T3)
# sfx
def sfx(fr): # list of (c2 period,vol, noise mode, vol)
    out=[]
    for p,v,n,nv in fr:
        if p is not None: out+=[0xC0|(p&15),0x40|(p>>4)&63]
        out+=[0xD0|v]
        if n is not None: out+=[0xE0|n]
        out+=[0xF0|nv,0x38]
    out+=[0xDF,0xFF,0x38,0]
    return out
X={}
X['laser']=sfx([(40+i*i*3,1+i,None,15) for i in range(11)])
X['elaser']=sfx([(150+(i%3)*30+i*8,3+i,None,15) for i in range(9)])
X['hit']=sfx([(500+(i&1)*200,2+i,4 if i==0 else None,3+i) for i in range(11)])
X['boom']=sfx([(600+i*12,min(15,2+i//3),(4 if i==0 else 5 if i==8 else 6 if i==18 else None),min(15,i//3)) for i in range(42)])
X['beep']=sfx([(140,3,None,15)]*3+[(105,4,None,15)]*4)
X['nope']=sfx([(420,3,None,15)]*8)
X['jump']=sfx([(max(20,900-i*10),min(15,4 if i<78 else 4+(i-78)),4 if i==0 else None,max(3,12-i//8) if i<78 else 3+(i-78)) for i in range(88)])
X['launch']=sfx([(300-i*4+(i&3)*10,3+i//5,5 if i==0 else None,2+i//4) for i in range(50)])
X['chime']=sfx([(p,3+i//2,None,15) for p in(212,168,142,106) for i in range(9)])
def cb(n,a): return 'const unsigned char %s[%d]={%s};\n'%(n,len(a),','.join(map(str,a)))
o=cb('mus_title',title)+cb('mus_dock',dock)+cb('mus_flight',flight)+''.join(cb('sfx_'+k,v) for k,v in X.items())
open('gen/bank5.c','w').write(o)
print(len(title),len(dock),len(flight),sum(map(len,X.values())))
