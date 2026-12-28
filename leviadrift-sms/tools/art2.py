"""Expansion art: new hide tiles, enemies, pickups, one hazard per beast, two guardians. All original."""
import numpy as np, math
from art import *
from art import C
# ---------- hide tiles (16 more, filling the 128-tile budget)
crk=seal.copy(); 
for (x,y) in [(7,1),(7,2),(8,3),(8,4),(7,5),(6,6),(9,6),(10,7),(5,7),(4,8),(11,8),(12,9),(8,9),(8,10),(9,11),(9,12),(3,9),(8,13)]: crk[y,x]=0
put("seck",onhull(crk,R<7.6))
def shut(k):      # k 0 closed .. 2 open
    a=np.where(R<7.4,disc(7.4,8,4),0).astype(int)
    gap=[0,2.2,5.2][k]
    core=np.where(R<2,15,np.where(R<3.6,14,13)); a=np.where((np.abs(Y-7.5)<gap)&(R<5.6),core,a)
    lid=(np.abs(np.abs(Y-7.5)-gap-.5)<.7)&(R<6); a=np.where(lid,12 if k else 5,a)
    a=np.where((R>=6)&(R<7.4),np.where(lit>0,10,6),a)
    if k==0: a[7:9,5:11]=12
    return onhull(a,R<7.4)
SHUT=[shut(k) for k in range(3)]
put("shut",SHUT[0])
def beacon(on):
    a=np.where(R<6.8,6,0); d=np.abs(X-7.5)+np.abs(Y-7.5)
    a=np.where(d<6,(14 if on else 8),a); a=np.where(d<4,(15 if on else 5),a); a=np.where(d<1.6,(13 if on else 4),a); a=np.where((R>=5.7)&(R<6.8),(3 if on else 10),a)
    return onhull(a,R<6.8)
put("beac",beacon(0)); put("bean",beacon(1))
# ---------- font icons in unused ASCII slots
ICON={}
def icon(ch,s): ICON[ord(ch)-32]=np.array([[int(v,16) if v!='.' else 0 for v in r] for r in s.split()])
icon('#',"........ ..dddd.. .deffed. .dfffed. .dfffed. .deeeed. ..dddd.. ........")   # seal
icon('$',"........ .3...... .23..... ..2233.. ffff33e. ..2233.. .23..... .3......")   # craft
icon('%',"........ ..3333.. .3....3. .3.22.3. .3.22.3. .3....3. ..3333.. ........")   # pulse
icon('&',"........ .333333. .322223. .322223. .322223. ..3223.. ...33... ........")   # shield
icon('^',"........ .....33. ..222.33 ......33 ..222.33 ......33 ..222.33 .....33.")   # wide shot
icon('=',"........ ........ ........ 22222222 ........ ........ ........ ........")   # radar line
icon(';',"........ ........ ...dd... ..deed.. ..deed.. ...dd... ........ ........")   # radar seal
icon('"',"........ ..cccc.. .c....c. .c.22.c. .c.22.c. .c....c. ..cccc.. ........")   # gate shut
icon('@',"........ ..eeee.. .effffe. .ef..fe. .ef..fe. .effffe. ..eeee.. ........")   # gate open
icon('[',"........ cccccccc eeeeeeee eeeeeeee dddddddd dddddddd cccccccc ........")   # bar full
icon(']',"........ 22222222 ........ ........ ........ ........ 22222222 ........")   # bar empty
icon('_',"........ ........ ...3.... ..3.3... 22...222 ..3.3... ...3.... ........")   # beacon
icon('`' if False else '\\',"........ .3...3.. ..3.3... ...3.... ..3.3... .3...3.. ........ ........")   # times sign
def font2():
    f=font()
    for i,a in ICON.items(): f[i]=a
    return f
# ---------- new enemies
dart=vm(art("""
................
................
..........bb....
SS.......bccb...
.sSS....bcWcbb..
..sSSbbbccWWccbb
OO.sSbccYYWWWWcc
ROOYYcccYRYWWWWW"""))
dart2=vm(art("""
................
................
................
.........bbb....
SSSS...bbcWcbb..
.sSSbbbbccWWccbb
.OOsSbccYYWWWWcc
OYYYYcccYRYWWWWW"""))
def puffer(k):
    y,x=np.mgrid[0:16,0:16]; r=np.hypot(x-7.5,y-7.5); a=np.arctan2(y-7.5,x-7.5); RR=5.2+k*1.3
    o=np.where(r<RR,np.where(x+y<13,C['G'],C['g']),0); o=np.where((r<RR+2.1)&(r>=RR)&(np.abs(np.sin(a*4+k*.4))>.86),C['Y'],o)
    o[6:9,3:6]=C['W']; o[7,4]=C['K']; o[6:9,10:13]=C['W']; o[7,11]=C['K']; o[10:12,6:10]=C['R']; return o
def seg(k):
    y,x=np.mgrid[0:16,0:16]; r=np.hypot((x-7.5)*1.0,(y-7.5)*(1.15 if k else 1.0)); o=np.where(r<7,C['P'],0); o=np.where(r<5.8,C['M'],o); o=np.where(r<3,C['Y'],o); o=np.where(r<1.6,C['W'],o)
    o=np.where((r<7)&(x+y>19)&(r>4.5),C['P'],o); o[0:2,6:10]=C['c'] if k else 0; o[14:16,6:10]=0 if k else C['c']; return o
def capsule(col,letter):
    y,x=np.mgrid[0:16,0:16]; r=np.hypot(np.maximum(np.abs(x-7.5)-2,0),y-7.5); o=np.where(r<6.8,C['W'],0); o=np.where(r<5.6,C[col],o)
    g=font()[ord(letter)-32]; o[4:12,4:12]=np.where(g>0,C['W'],o[4:12,4:12]); return o
arc=np.zeros((16,8),int)
for y in range(16):
    x=int(round(6-((y-7.5)/7.5)**2*5.5)); arc[y,max(0,x-1)]=C['c']; arc[y,x]=C['W']
PLAY=[("DART_R",dart),("DART_R2",dart2),("DART_L",F(dart)),("DART_L2",F(dart2)),("PUFF",puffer(0)),("PUFF2",puffer(1)),("SEG",seg(0)),("SEG2",seg(1)),
      ("CAP_W",capsule('b','W')),("CAP_S",capsule('G','S')),("CAP_P",capsule('P','P')),("CAP_1",capsule('R','1')),("ARC_R",arc),("ARC_L",F(arc))]
# ---------- hazards, one per beast
def blob(cols,seed,sx=1,sy=1,rad=7.4):
    y,x=np.mgrid[0:16,0:16]; n=np.random.RandomState(seed).rand(16,16)*1.8; r=np.hypot((x-7.5)*sx,(y-7.5)*sy)+n
    o=np.zeros((16,16),int)
    for i,c in enumerate(cols): o=np.where(r<rad*(1-i/len(cols)),C[c],o)
    return o
jet=[blob("bcW",1,1.3,.8),blob("bcW",2,1.0,.9),blob("dbc",3,1.4,1.4,6)]
def spark(k):
    o=blob("bcWW",9+k,1,1,5.6); 
    for i in range(6):
        a=i*math.pi/3+k*.5; 
        for d in range(4,8): 
            y=int(7.5+math.sin(a+(d&1)*.25)*d);x=int(7.5+math.cos(a+(d&1)*.25)*d); o[y,x]=C['W'] if d<6 else C['Y']
    return o
y16,x16=np.mgrid[0:16,0:16]; r16=np.hypot(x16-7.5,y16-7.5)
turret=np.where(r16<7.5,C['s'],0); turret=np.where(r16<6.4,np.where(x16+y16<14,C['S'],C['s']),turret); turret=np.where(r16<4,C['K'],turret); turret=np.where(r16<2.8,C['R'],turret); turret=np.where(r16<1.4,C['Y'],turret)
quill=np.zeros((16,32),int)
for x in range(32):
    w=min(2.6,(x+1)*.18) if x<24 else 2.6+(x-24)*.35
    for y in range(16):
        if abs(y-7.5)<=w: quill[y,x]=C['W'] if y<7 else C['c'] if y<9 else C['b']
        if x>=26 and abs(y-7.5)<=w and (x&1): quill[y,x]=C['O']
warn=np.zeros((16,16),int)
for y in range(16):
    for x in range(16):
        if abs(x-7.5)*1.9<=y: warn[y,x]=C['Y'] if abs(x-7.5)*1.9<=y-2 and y<15 else C['R']
warn[5:10,7:9]=C['K'];warn[11:13,7:9]=C['K']
pist=np.zeros((48,16),int)
for y in range(48):
    e=min(y,47-y); w=8 if e>4 else 4+e
    for x in range(8-w,8+w):
        pist[y,x]=[C['K'],C['S'],C['W'],C['S'],C['S'],C['s'],C['s'],C['K']][x//2]
        if 6<e and (y//4)&1 and 4<=x<12: pist[y,x]=C['Y']
bone=blob("sSW",5,1,1,7.8); bone[6:10,6:10]=C['K']; bone[7:9,7:9]=C['R']
HAZ=[[("JET",jet[0]),("JET2",jet[1]),("PUFFLET",jet[2])],[("SPARK",spark(0)),("SPARK2",spark(1))],[("TURRET",turret)],[("QUILL_L",quill),("QUILL_R",F(quill)),("WARN",warn)],[("PISTON",pist)],[("BONE",bone)]]
# ---------- guardians, 32x32, two frames
def warden(k):    # beast 3: a crowned barnacle-mother, tentacles and one red eye
    y,x=np.mgrid[0:32,0:32]; u=np.abs(x-15.5); v=y-15.5; r=np.hypot(u,v*1.1); o=np.zeros((32,32),int)
    t=(v>4)&(np.abs(u-(4+3.4*((v*.32+k*1.6)%1.0>.5)))<1.7)&(v<15.5); o[t]=C['P']; t2=(v>2)&(v<13)&(np.abs(u-(11+1.5*np.sin(v*.6+k*2)))<1.5); o[t2]=C['M']
    shell=(r<13)&(v<6); o[shell]=C['g']; rib=shell&((np.floor(u/2.6).astype(int)&1)==0); o[rib]=C['G']; o[shell&(r>11.6)]=C['K']
    crown=(v<-9)&(v>-16+u*.35+((u%5)>2.5)*3); o[crown]=C['Y']
    o[(r<7.6)&(v<7)]=C['K']; o[r<6.4]=C['W']; o[r<4.3]=C['R']; o[r<2.4]=C['K']; o[(np.hypot(x-14,y-13)<1.3)]=C['W']
    if k: o[(r<6.4)&(v<-3)]=C['g']
    return o
def ossuar(k):    # beast 6: horned bone mask with a burning core
    y,x=np.mgrid[0:32,0:32]; u=np.abs(x-15.5); v=y-15.5; o=np.zeros((32,32),int)
    horn=(np.abs(np.hypot(u-7,v+4)-8)<2.2)&(u>8)&(v<0); o[horn]=C['O']; o[horn&(v<-7)]=C['Y']
    face=(u<10.5-np.maximum(v-2,0)*.55)&(v>-9)&(v<13); o[face]=C['S']; o[face&(u<4)]=C['W']; o[face&(v>-9)&(v<-6.5)]=C['W']; o[face&(u>8-np.maximum(v-2,0)*.55)]=C['s']
    e=np.hypot(u-5,(v+1)*1.2); o[e<3.4]=C['K']; o[e<2.1]=C['R']; o[e<1.0]=C['Y']
    m=(v>6)&(v<(9.5+k*2))&(u<5); o[m]=C['K']; o[m&((u.astype(int)&1)==0)&(v<8)]=C['W']
    fl=(v>12)&(u<6-((v+k*2)%3))&(v<16); o[fl]=C['R']; o[(np.hypot(u,v+5.5)<1.8)]=C['M']
    return o
GUARD={2:[("GUARD_A",warden(0)),("GUARD_A2",warden(1))],5:[("GUARD_B",ossuar(0)),("GUARD_B2",ossuar(1))]}
mark=np.zeros((16,8),int)
for y,w in ((0,3),(1,2),(2,1)): mark[y,3-w+1:3+w]=C['W']; mark[7-y,3-w+1:3+w]=C['W']
