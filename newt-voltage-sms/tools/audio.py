"""Original tunes and effects -> PSGlib streams."""
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def per(m): return max(1,min(1023,round(3579545/32/(440*2**((m-69)/12)))))
def note(s): 
    a=1 if '#' in s else 0; return 12*(int(s[-1])+1)+N[s[0]]+a
CH={'Am':'A C E','F':'F A C','G':'G B D','C':'C E G','Em':'E G B','Dm':'D F A','E':'E G# B','Bb':'A# D F','Gm':'G A# D','A':'A C# E','D':'D F# A','Eb':'D# G A#','Cm':'C D# G','Fm':'F G# C'}
def render(ch,mel,spd,drum,bassp,arp=1,lead=1):
    """ch: chord per bar; mel: 16 tokens/bar ('-' hold, '.' rest)"""
    toks=mel.split(); assert len(toks)==16*len(ch),(len(toks),len(ch)*16)
    frames=[]; ln=None; la=0
    for i,tk in enumerate(toks):
        c=[N[x[0]]+('#' in x) for x in CH[ch[i//16]].split()]; s=i%16
        if tk=='.': ln=None
        elif tk!='-': ln=note(tk); la=0
        ba=bassp[s]
        for f in range(spd):
            R={}
            if ln is not None:
                v=[1,1,2,2,3][min(la//2,4)]+min(6,la//10); vb=(la>16)*(((la//3)%2)*2-1)
                R[0]=(per(ln)+vb,v if lead else v+2)
            else: R[0]=(0,15)
            la+=1
            an=60+c[(i*spd+f)//2%3] if arp==1 else 60+c[(i//1)%3]+(12 if i%4==3 else 0)
            R[1]=(per(an),min(15,6+f//2+(0 if s%2==0 else 2)))
            if ba=='.': R[2]=(0,15)
            else: R[2]=(per(36+12+c[0]+(12 if ba=='o' else 7 if ba=='5' else 0)),min(15,2+f//2 if ba!='h' else 4))
            dr=drum[s]; nv={'k':[2,6,11],'s':[1,3,5,8,11],'h':[8,12]}.get(dr,[]); 
            R[3]=({'k':6,'s':5,'h':4}.get(dr,4), nv[f] if f<len(nv) else 15)
            if dr=='k' and f<2: R[2]=(700+f*200,0)
            frames.append(R)
    return frames
def encode(frames,loop=True):
    cur={}; out=[]
    for R in frames:
        b=[]
        for c in range(4):
            t,v=R.get(c,(0,15)); pt,pv=cur.get(c,(None,None))
            if v<15 and t!=pt:
                if c==3: b.append(0xE0|t)
                else:
                    if pt is None or (t>>4)!=(pt>>4): b+=[0x80|c<<5|t&15,0x40|t>>4]
                    else: b.append(0x80|c<<5|t&15)
                pt=t
            if v!=pv: b.append(0x90|c<<5|v)
            cur[c]=(pt,v)
        out.append(b)
    # frame = data + wait; merge empties
    s=[];i=0
    while i<len(out):
        s+=out[i]; n=0
        while i+1<len(out) and not out[i+1] and n<7: n+=1;i+=1
        s.append(0x38+n); i+=1
    # note: tone latch without data byte only rewrites low nibble, fine on the SN76489
    return lz(s)+[0] if not loop else [1]+lz(s,1)+[0]
def lz(s,base=0):
    out=[]; lit=[]  # lit[i] True when out[i] is a raw byte
    idx={}; i=0
    def add(b,l): 
        out.append(b); lit.append(l); k=len(out)
        if k>=4 and all(lit[k-4:k]): idx.setdefault(tuple(out[k-4:k]),[]).append(k-4)
    while i<len(s):
        best=(0,0)
        for p in idx.get(tuple(s[i:i+4]),[])[-400:]:
            n=4
            while n<51 and i+n<len(s) and p+n<len(out) and lit[p+n] and out[p+n]==s[i+n]: n+=1
            if n>best[0]: best=(n,p)
        n,p=best
        if n>=5:
            o=p+base; add(0x08+n-4,False); add(o&255,False); add(o>>8,False); i+=n
        else: add(s[i],True); i+=1
    return out
def expand(d):
    o=[];i=0
    while i<len(d):
        b=d[i]
        if 8<=b<0x38: 
            a=d[i+1]|d[i+2]<<8; o+=d[a:a+b-4]; i+=3
        else:
            if b>1:o.append(b)
            i+=1
    return o
D1="k.h.s.h.k.k.s.hh"; D2="k.hhs.h.kkh.s.sh"; D3="k.h.k.h.s.h.kshs"; D0="k...h...s...h..."
S={}
S['mus_title']=(render(['Dm','Bb','F','C','Dm','Bb','Gm','A'],
 "D5 - - A4 - - D5 - F5 - E5 - D5 - C5 - "  "D5 - - - F4 - A#4 - D5 - - - - - . . "
 "C5 - - A4 - - C5 - F5 - G5 - A5 - F5 - "  "G5 - - - - - E5 - C5 - - - - - . . "
 "D5 - - A4 - - D5 - F5 - E5 - D5 - F5 - "  "A#5 - - - A5 - F5 - D5 - - - - - . . "
 "G5 - - F5 - - D5 - A#4 - D5 - G5 - F5 - " "E5 - - - C#5 - - - A4 - - - - - . .",8,D0,"x...x...5...x.o.",2),1)
S['mus_1']=(render(['C','G','Am','F','C','G','F','G','Am','Em','F','C','Dm','F','G','G'],
 "E5 - G5 - - E5 - C5 - - D5 - E5 - . . " "D5 - B4 - - D5 - G5 - - - - F#5 - G5 - "
 "A5 - - G5 - E5 - C5 - - E5 - D5 - C5 - " "A4 - C5 - F5 - - - E5 - C5 - - - . . "
 "E5 - G5 - - E5 - C5 - - D5 - E5 - . . " "D5 - B4 - - D5 - G5 - - - - A5 - B5 - "
 "C6 - - A5 - F5 - A5 - - G5 - F5 - A5 - " "G5 - - - D5 - G5 - - - - - - - . . "
 "C5 - A4 - C5 - E5 - A5 - - - G5 - E5 - " "G5 - - - B4 - E5 - - - - - . . . . "
 "A4 - F4 - A4 - C5 - F5 - - - E5 - C5 - " "E5 - - - G4 - C5 - - - - - . . . . "
 "D5 - F5 - A5 - - F5 - - A5 - D6 - - - " "C6 - A5 - F5 - - A5 - - F5 - C5 - - - "
 "B4 - D5 - G5 - - D5 - - G5 - B5 - - - " "D6 - - - B5 - - - G5 - - - D5 - G5 -",6,D1,"x.xo..x.x.xo.x5."),1)
S['mus_2']=(render(['Em','Em','C','D','Em','Em','Am','D','C','D','Em','G','C','D','E','E'],
 "E5 . E5 . G5 - E5 - . . B4 - D5 - . . " "E5 . E5 . B5 - A5 - G5 - - - . . . . "
 "C5 . C5 . E5 - G5 - - - E5 - C5 - . . " "D5 - F#5 - A5 - - - F#5 - D5 - . . . . "
 "E5 . E5 . G5 - E5 - . . B4 - D5 - . . " "E5 . E5 . B5 - D6 - B5 - - - . . . . "
 "C6 - - A5 - - E5 - A5 - - G5 - - E5 - " "F#5 - - - D5 - E5 - F#5 - A5 - . . . . "
 "G5 - - - E5 - - - C5 - E5 - G5 - - - " "A5 - - - F#5 - - - D5 - F#5 - A5 - - - "
 "B5 - - G5 - - E5 - - - G5 - B5 - - - " "D6 - - B5 - - G5 - - - A5 - B5 - - - "
 "C6 - G5 - E5 - C6 - B5 - G5 - E5 - . . " "A5 - F#5 - D5 - A5 - G5 - F#5 - D5 - . . "
 "E5 - G#5 - B5 - E6 - - - - - D6 - B5 - " "G#5 - - - B4 - - - E5 - - - . . . .",6,D2,"xx.xo.x.xx.xo.5."),1)
S['mus_3']=(render(['Cm','Cm','Eb','Bb','Fm','Cm','G','G','Eb','Bb','Cm','Fm','Eb','Bb','G','G'],
 "G5 - - D#5 - - C5 - D5 - D#5 - G5 - - - " "C6 - - - A#5 - G5 - - - - - . . . . "
 "A#5 - - G5 - - D#5 - F5 - G5 - A#5 - - - " "D6 - - - C6 - A#5 - F5 - - - . . . . "
 "G#5 - - F5 - - C5 - F5 - G#5 - C6 - - - " "G5 - - - D#5 - C5 - - - D#5 - G5 - - - "
 "B5 - - G5 - - D5 - G5 - B5 - D6 - - - " "G5 - - - - - B4 - D5 - F5 - G5 - . . "
 "D#5 - G5 - A#5 - D#6 - - - D6 - A#5 - G5 - " "F5 - A#5 - D6 - - - C6 - A#5 - F5 - . . "
 "D#5 - G5 - C6 - D#6 - - - D6 - C6 - G5 - " "G#5 - C6 - F5 - - - G#5 - G5 - F5 - . . "
 "G5 - - - A#5 - - - D#6 - - - A#5 - - - " "F5 - - - A#5 - - - D6 - - - A#5 - - - "
 "B5 - - - D6 - - - G5 - - - B5 - - - " "D5 - G5 - B5 - D6 - B5 - G5 - D5 - . .",5,D1,"xox.xox.xox.5o5."),1)
S['mus_boss']=(render(['Am','Bb','Am','Bb','Dm','Eb','E','E'],
 "A4 . A4 . C5 . A4 . D#5 - D5 - C5 - A4 - " "A#4 . A#4 . D5 . A#4 . F5 - E5 - D5 - A#4 - "
 "A4 . A4 . C5 . A4 . E5 - D#5 - D5 - C5 - " "A#4 . D5 . F5 . A#5 - - - A5 - F5 - D5 - "
 "D5 . D5 . F5 . A5 - - - G5 - F5 - D5 - " "D#5 . D#5 . G5 . A#5 - - - G5 - D#5 - . . "
 "E5 - - B4 - - G#4 - B4 - E5 - G#5 - B5 - " "E5 . G#5 . B5 . E6 - - - D6 - B5 - G#5 -",5,D3,"xxoxxxoxxxoxx5x5"),1)
S['mus_win']=(render(['C','F','G','C'],
 "C5 - E5 - G5 - C6 - - - G5 - C6 - - - " "A5 - - - F5 - A5 - C6 - - - - - . . "
 "B5 - G5 - B5 - D6 - - - B5 - D6 - - - " "E6 - - - C6 - - - - - - - - - . .",5,D0,"x...x...5...x..."),0)
S['mus_over']=(render(['Am','F','E','Am'],
 "E5 - - - C5 - - - A4 - - - - - - - " "C5 - - - A4 - - - F4 - - - - - - - "
 "B4 - - - G#4 - - - E4 - - - - - - - " "A4 - - - - - - - - - - - . . . .",7,"................","x.......5......."),0)
import re
def mel(t):       # "E5:4" style, written tight: note octave length, r = rest
    o=[]
    for bar in t.split('|'):
        n=0
        for m in re.finditer(r'(r|[A-G]#?\d)(\d+)',bar):
            k=int(m[2]); n+=k; o+=[('.' if m[1]=='r' else m[1])]+['.' if m[1]=='r' else '-']*(k-1)
        assert n==16,(bar,n)
    return ' '.join(o)
def hand(name,ch,t,spd,dr,ba,dr2=None,ba2=None,arp=1):
    m=mel(t); S[name]=(render(ch,m,spd,dr,ba,arp,1)+render(ch,m,spd,dr2 or dr,ba2 or ba,3-arp,1),1)
D4="k.k.s.h.k.k.s.h."; D5="k..hs..hk.khs..h"
hand('mus_intro',['Am','F','C','G','Am','F','G','E'],"A42C52E54D52C52A42r2|A42C52F54E52F52A54|G56E52C54D52E52|D56B42G44r4|E52E52A54G52E52D52C52|F54A54C64A52F52|G52A52B54D64B52G52|G#54B54E66r2",6,D2,"xx.xo.x.xx.xo.5.",D1,"xoxxxoxxxoxxxo5.")
hand('mus_select',['Dm','C','Bb','C','Dm','F','Gm','A'],"A44D54F56r2|E54G54C54r4|D54F54A#54A52F52|G58E54r4|F52E52D54A54F54|C54F54A56r2|A#54A52G52D58|C#54E54A56r2",7,D0,"x.x.o...x.x.5...",arp=2)
hand('mus_cold',['Em','D','C','D','Am','Em','C','B' if 0 else 'D'],"B58G54F#54|A512F#54|G56E52C54E54|F#512r4|C64B54A54E54|G58E54B44|E54G54C68|A54F#54D54r4",7,D0,"x...o...x...5.o.",D5,arp=2)
hand('mus_dock',['F','Dm','Bb','C','F','Am','Bb','C'],"C56A44C52F54|D56A44D52F54|F56D54A#44D52|E58G54r4|A56G52F54C54|E58C54A44|D52F52A#54A54F54|G58E54C54",8,D5,"x..x..o.x..x..5.",arp=2)
hand('mus_metro',['Gm','Gm','Eb','F','Gm','Cm','Eb','D'],"G52r2G52A#52D64A#54|G52r2G52F52D54r4|D#52r2D#52G52A#54G54|F52A52C64A54F54|D62C62A#52G52D54G54|C64D#64D64C64|A#52G52D#54G54A#54|A56F#52D54r4",5,D3,"xx.xxx.xxx.xxo5.",D2)
hand('mus_prism',['A','F','A','F','Dm','A','F','E'],"E54A54C#66r2|C64A54F54A54|E54A54C#64E64|F64C64A58|D64A54F54A54|C#64A54E58|F54A54C64F64|E66B52G#54r4",7,D5,"x.o.x.o.x.o.x5o.",arp=2)
hand('mus_scrap',['Em','G','A','Em','Em','C','D','E'],"E52r2E52G52B54A52G52|D52r2G52B52D64B54|C#64A52E52A54G54|E58r2E52G52A52|B54B52A52G54E54|G54E52G52C64B52A52|A52F#52D54A54F#54|G#54B54E64r4",6,D2,"xxoxx.oxxxoxx.5o",D1)
hand('mus_spire1',['Cm','Eb','Fm','G','Cm','Bb','Fm','G'],"C54D#54G54F52D#52|A#54G54D#58|G#54F52G#52C64A#52G#52|G56D52B44r4|C62r2C62A#52G54D#54|D64A#52F52A#58|C64G#54F54G#54|G52B52D64G64r4",6,D1,"xoxxoxxoxoxxox5o",D4)
hand('mus_spire2',['Dm','Eb','Dm','Eb','Gm','Dm','Bb','A'],"D52D52F52A52D64A54|D#64A#54G54D#54|D52D52F52A52F64D64|D#66A#52G58|D64A#54G54A#54|A54F54D54F54|D62A#52F52A#52D64F64|E64C#64A54r4",5,D3,"x.xoxx.ox.xoxx5o")
hand('mus_final',['Am','F','Dm','E','Am','F','G','E'],"A52C62E64D62C62B54|C64A52C62F68|D62F62A54F52D52F54|E54G#54B58|E64E62D62C64A54|F64C64A54F54|G52B52D64G64F62D62|E66B52G#54E54",5,D3,"xoxoxoxoxoxoxo5o",D1)
hand('mus_end',['C','Am','F','G','C','Em','F','C'],"G56E52G54C64|C66B52A54E54|A56G52F54A54|B58G54D54|E64D62C62G58|B54G54E58|A54C64B52A52G54|C612r4",8,D0,"x...5...o...5...",arp=2)
def sweep(c,seq):  # [(freq period, vol)] on channel 2 or noise 3
    o=[]
    for t,v in seq: o+=([0x80|c<<5|t&15,0x40|t>>4] if c<3 else [0xE0|t])+[0x90|c<<5|v,0x38]
    return o+[0x90|c<<5|15,0x38,0]
SF={
'sfx_shot':(2,[(120+i*28,2+i) for i in range(6)]),
'sfx_mid':(2,[(260-i*22,1+i//2) for i in range(9)]),
'sfx_big':(2,[(500-(i*37)%300 -i*8,i//3) for i in range(18)]),
'sfx_jump':(2,[(420-i*30,4+i//2) for i in range(7)]),
'sfx_dash':(3,[(4,3),(4,3),(5,4),(5,5),(5,7),(6,9),(6,11)]),
'sfx_hit':(3,[(5,2),(4,4),(4,7)]),
'sfx_boom':(3,[(5,0),(6,0),(6,1),(5,2),(6,3),(6,4),(6,6),(6,8),(6,10),(6,12)]),
'sfx_hurt':(2,[(300+(i%2)*200+i*20,1+i//3) for i in range(14)]),
'sfx_horn':(2,[(p,2) for p in(240,240,240,190,190,190,240,240,240,190,190,190)]),
'sfx_item':(2,[(p,2) for p in(214,214,170,170,143,143,107,107,107)]),
'sfx_ready':(2,[(p,5) for p in(160,120,160,120)]),
}
DATA={k:encode(f,bool(l)) for k,(f,l) in S.items()}
for k,(c,s) in SF.items(): DATA[k]=sweep(c,s)
CHN={k:c for k,(c,_) in SF.items()}
if __name__=='__main__':
    for k,v in DATA.items(): print(k,len(v))
    print(sum(map(len,DATA.values())))
