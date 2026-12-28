"""The soundtrack: every song is a list of sections played through tools/arrange.py."""
from arrange import Song
from themes import T
import re
def lanes(**k):return k
# ---- drum bars (X hard, x normal, o soft)
ROCK=lanes(k='X.....x.X.x.....',s='....X.......X...',h='x.x.x.x.x.x.x.x.')
ROCK2=lanes(k='X..x..x.X.x..x..',s='....X..o....X..o',h='x.x.x.x.x.x.x.x.',o='..............x.')
HALF=lanes(k='X.........x.....',s='........X.......',h='x...o...x...o...')
HALF2=lanes(k='X.....x...x.....',s='........X.....o.',h='x...o...x...o.o.')
FUNK=lanes(k='X..x......x..x..',s='....X..o.o..X...',h='x.xxx.x.x.xxx.x.')
FUNK2=lanes(k='X..x..x...x.....',s='....X..o.o..X..o',h='x.xxx.x.x.x.x...',o='..............x.')
FOUR=lanes(k='X...X...X...X...',p='....x.......x...',o='..x...x...x...x.')
FOUR2=lanes(k='X...X...X...X.x.',p='....x.......x..o',o='..x...x...x...x.',h='x...x...x...x...')
DNB=lanes(k='X.........X.....',s='....X..o.o..X...',h='x.x.x.x.x.x.x.x.')
DNB2=lanes(k='X..x......X.....',s='....X..o.o..X.o.',h='x.x.x.x.x.x.x.x.')
FORGE=lanes(k='X..X..X.X..X..x.',s='....X.......X...',T='......x.......x.',h='x...x...x...x...')
FORGE2=lanes(k='X..X..X.X..X....',s='....X.......X...',t='......x...x.....',f='..............X.')
GALLOP=lanes(k='X.xxX.xxX.xxX.xx',s='....X.......X...',h='x...x...x...x...')
GALLOP2=lanes(k='X.xxX.xxX.xxX...',s='....X.......X.xx',h='x...x...x...x...')
MARCH=lanes(k='X.......X.......',s='X..ooo..x..ooooo',f='X.......x.......')
KICKS=lanes(k='X...X...X...X...')
HATS=lanes(h='x.o.x.o.x.o.x.o.')
FILL=lanes(k='X...X...........',s='....X.x.X.......',T='........x.x.....',t='...........xx...',f='.............xXX')
FILL2=lanes(k='X.......X.......',s='X.x.x.xxX.xxXXXX')
FILL3=lanes(k='X...X...X...X...',p='....x...x.x.xxxx')
def title():
    s=Song(8);A='Dm Dm BbM7 C Dm Gm Bb A'
    B=['81 - - - 77 - 79 - 81 - - - 84 - - -','79 - - - 76 - 77 - 79 - - - 72 - - -','77 - - - 74 - 76 - 77 - - - 81 - - -','82 - 81 - 77 - - - 74 - 77 - 82 - - -',
       '84 - - - 81 - 82 - 84 - - - 89 - - -','88 - - - 84 - 79 - 76 - - - 79 - - -','82 - - - 81 - 79 - 82 - - - 86 - - -','85 - - - 81 - - - 76 - 73 - 69 - - -']
    s.add('Dm Dm Bb A',compi='bell',comp='arp',arp='012345432101',cv=6,bass='0---------------',bassi='synbass',bv=6,drums=[{},{},HALF,HALF],crash=False,fill=FILL,shake='x...o...')
    s.add(A,T[0],lead='brass',har='echo',compi='strings',comp='pad',cv=5,bass='0..0..0.0..0.8.7',psg='0213',pv=8,drums=[HALF,HALF2],fill=FILL,scoop=True)
    s.add('F C Dm Bb F C Gm A',B,lead='flute',har='third',compi='epiano',comp='arp',arp='021324',rate=2,cv=3,bass='0---..0-5---8---',psg='0.2.1.3.',pv=9,drums=[ROCK,ROCK2],fill=FILL)
    s.add(A,T[0],lead='brass',har='third',hari='brass',compi='strings',comp='pad',cv=3,bass='0.00.00.0.00.8.a',psg='0213',pv=7,shake='x.o.x.o.',drums=[ROCK,ROCK2],fill=FILL2,scoop=True)
    s.add('Bb C Dm Dm Bb C A A',['. '*16]*4+['74 - - - 77 - - - 82 - - - 86 - - -','84 - - - 79 - - - 76 - - - 72 - - -','73 - - - 76 - - - 81 - - - - - - -','81 - - - - - - - - - - - . . . .'],lead='bell',lv=-5,har='echo',compi='strings',comp='pad',cv=4,bass='0-------0-------',bv=4,drums=[HATS,HATS,HALF,HALF,HATS,HATS,HALF,HALF],crash=False,fill=FILL,shake='o...o...')
    return s
def cinder():
    s=Song(6);G='X.xX.xX.X.xX.xX.'
    s.add('A5 A5 F5 G5',lead='guitar',compi='guitar',comp=[G,G,G,'X.xX.xX.X-------'],cv=9,centre=57,bassi='pick',bass='00.00.0.00.00.0a',drums=[KICKS,KICKS,ROCK,ROCK],fill=FILL2)
    s.add('Am Am F G Am Am F Em',T[1][:8],lead='saw',har='echo',compi='stab',comp='X..x..X.....x...',cv=8,bassi='pick',bass='00.80.0.00.80.7a',psg='0123',pv=9,drums=[ROCK,ROCK2],fill=FILL,scoop=True)
    s.add('C G Dm Am F G Em E7',T[1][8:],lead='saw',har='third',compi='strings',comp='pad',cv=5,bassi='pick',bass='0.00.0.00.0.0.5a',psg='024135',pv=8,shake='x.x.',drums=[ROCK2,ROCK2],fill=FILL2,scoop=True)
    s.add('F G Am Am F G E7 E7',['81 - 84 - 89 - 84 - 81 - 77 - 81 - 84 -','83 - 86 - 91 - 86 - 83 - 79 - 83 - 86 -','88 - - - - - 84 - 81 - - - 76 - - -','81 . 81 . 84 - 83 - 81 - - - . . . .','77 - 81 - 84 - 81 - 89 - - - 88 - 84 -','79 - 83 - 86 - 83 - 91 - - - 89 - 86 -','88 - - - 83 - - - 80 - - - 76 - - -','88 - 86 - 83 - 80 - 76 - - - . . . .'],
      lead='guitar',har='octave',hari='guitar',lv=3,compi='stab',comp='X-..x...X-..x...',cv=9,bassi='pick',bass='0.8.0.8.0.8.0.8.',psg='0.1.2.1.',pv=9,drums=[ROCK,ROCK2],fill=FILL,scoop=True)
    s.add('Am Am F G',compi='pluck',comp='arp',arp='01232123',cv=3,bassi='pick',bass='0-----0-------0-',bv=2,drums=[HATS,HATS,HALF,ROCK],crash=False,fill=FILL2,shake='o.x.')
    s.add('Am Am F G Am Am F E7',T[1][:7]+['83 - - - 80 - - - 76 - - - . . . .'],lead='saw',har='third',hari='guitar',compi='guitar',comp='X..X..X.....X...',cv=11,centre=57,bassi='pick',bass='00.80.0.00.80.7a',psg='0123',pv=8,shake='x.x.',drums=[ROCK2,ROCK2],fill=FILL,scoop=True)
    return s
def tidal():
    s=Song([7,6])
    C=['84 - - - 83 - 81 - 79 - - - 76 - - -','77 - - - 81 - 84 - 86 - - - 84 - 81 -','83 - - - 86 - 83 - 79 - - - 74 - - -','76 - 79 - 84 - 83 - 79 - - - . . . .','81 - - - 84 - 88 - 89 - - - 88 - 84 -','86 - - - 83 - 79 - 83 - - - 79 - - -','81 - 86 - 84 - 81 - 77 - 81 - 86 - - -','83 - - - 86 - - - 91 - - - - - - -']
    S='..X..x....X..x..';W='0..0.8..0.0.5.8a'
    s.add('CM7 Am7 FM7 G',compi='epiano',comp=S,cv=2,bassi='slap',bass=W,drums=[HATS,FUNK,FUNK,FUNK2],crash=False,fill=FILL,shake='o.xo')
    s.add('CM7 C Am7 Am7 F F G G',T[2][:8],lead='square',har='echo',compi='epiano',comp=S,cv=4,bassi='slap',bass=[W,'0..8..0.7..8.5.a'],shake='o.xo',drums=[FUNK,FUNK2],fill=FILL)
    s.add('Dm7 G Em7 Am7 F G C G',T[2][8:],lead='square',har='third',hari='epiano',compi='strings',comp='pad',cv=5,bassi='slap',bass='0..0..8.0..5.0.a',psg='0213',pv=9,drums=[FUNK,FUNK2],fill=FILL2)
    s.add('Am7 Dm7 G CM7 FM7 Em7 Dm7 G',C,lead='flute',har='echo',compi='epiano',comp='X---..x-....X-..',cv=4,bassi='slap',bass='0---..0.5---..8.',bv=2,shake='x.o.',drums=[HALF,HALF2,HALF,HALF2,FUNK,FUNK2,FUNK,FUNK2],fill=FILL)
    s.add('FM7 G Em7 Am7',compi='pluck',comp='arp',arp='02413524',cv=2,bassi='slap',bass='0-......0-....8a',drums=[KICKS,KICKS,FUNK,FUNK],crash=False,fill=FILL2,shake='x.o.')
    s.add('CM7 C Am7 Am7 F F G G',T[2][:8],lead='brass',har='third',hari='square',compi='epiano',comp=S,cv=4,bassi='slap',bass=[W,'0..8..0.7..8.5.a'],psg='0.2.1.3.',pv=8,shake='o.xo',drums=[FUNK2,FUNK2],fill=FILL)
    return s
def storm():
    s=Song(5);R='00.0.00.0.0.00.a'
    BR=['79 - - - - - - - 76 - - - 79 - - -','78 - - - - - - - 81 - - - 74 - - -','76 - - - 79 - - - 83 - - - 79 - - -','71 - - - - - - - - - - - . . . .','81 - - - - - 79 - 76 - - - 72 - - -','78 - - - - - 76 - 74 - - - 69 - - -','76 - - - - - - - 78 - - - 83 - - -','75 - - - - - - - 71 - - - . . . .']
    s.add('Em Em Em Em C D Em Em',compi='pluck',comp='arp',arp='0120321',cv=2,bassi='synbass',bass=[R,R],bv=1,drums=[KICKS,KICKS,KICKS,KICKS,DNB,DNB,DNB,DNB2],fill=FILL2,shake='o.x.')
    s.add('Em Em Em Em CM7 D Em Em',T[3][:8],lead='saw',har='echo',compi='stab',comp='X.....x...X.....',cv=8,bassi='synbass',bass='0.0800.80.0800.7',psg='0123',pv=9,drums=[DNB,DNB2],fill=FILL)
    s.add('Am Am Em Em C D Bm Bm',T[3][8:],lead='saw',har='third',hari='square',compi='strings',comp='pad',cv=5,bassi='synbass',bass=R,psg='024',pv=8,drums=[DNB2,DNB2],fill=FILL2)
    s.add('C D Em Em Am D Bsus B',BR,lead='flute',har='third',hari='strings',lv=1,compi='bell',comp='arp',arp='01234543',rate=2,cv=6,bassi='synbass',bass='0-------0-------',bv=3,drums=[HALF,HALF,HALF,HALF2],crash=True,fill=FILL,shake='o.o.x.o.')
    s.add('Em Em C D',compi='stab',comp='X.X.x.X.x.X.X.x.',cv=6,bassi='synbass',bass='0.0.0.0.0.0.0.0.',drums=[FOUR,FOUR,FOUR,FOUR2],fill=FILL3,shake='x.o.')
    s.add('Em Em Em Em CM7 D Em B',T[3][:7]+['83 . 83 . 87 . 83 . 90 - - - 87 - - -'],lead='saw',har='octave',hari='guitar',compi='strings',comp='pad',cv=4,bassi='synbass',bass='0.0800.80.0800.7',psg='0123',pv=7,shake='x.o.',drums=[DNB2,DNB2],fill=FILL2,scoop=True)
    return s
def glacier():
    s=Song(7);O='0.8.0.8.0.8.0.8.'
    C=['86 - - - - - 82 - 89 - - - 86 - - -','88 - - - - - 84 - 91 - - - 88 - - -','89 - - - 88 - 86 - 81 - - - 86 - - -','84 - - - - - 81 - 77 - - - 81 - - -','82 - - - 86 - 89 - 94 - - - 89 - - -','91 - - - 88 - 84 - 79 - - - 84 - - -','85 - - - - - - - 88 - - - 81 - - -','85 - 88 - 93 - - - - - - - . . . .']
    s.add('Dm Bb F C',compi='bell',comp='arp',arp='024135',rate=1,cv=3,bassi='synbass',bass='0---------------',bv=5,shake='o...',drums=None)
    s.add('Dm Dm Bb C Dm F Gm A',T[4][:8],lead='pluck',lv=-9,har='echo',hari='bell',compi='strings',comp='pad',cv=4,bassi='synbass',bass='0---..0-0---..8-',bv=2,shake='o.x.',drums=[KICKS,KICKS,FOUR,FOUR],crash=False,fill=FILL3)
    s.add('Bb C Dm Dm Gm Bb C A',T[4][8:],lead='square',har='third',hari='bell',compi='strings',comp='pad',cv=4,bassi='synbass',bass=O,psg='0213',pv=9,shake='x.o.',drums=[FOUR,FOUR2],fill=FILL3)
    s.add('Bb C Dm F Bb C A A',C,lead='saw',har='third',hari='saw',compi='stab',comp='X..X..X...X..X..',cv=6,bassi='synbass',bass='..0...0...0...0.',psg='024135',pv=7,shake='x.o.',drums=[FOUR2,FOUR2],fill=FILL2,scoop=True)
    s.add('Gm Bb F C',['86 - - - - - - - 82 - - - - - - -','89 - - - - - - - 86 - - - - - - -','84 - - - - - - - 81 - - - - - - -','79 - - - - - - - 76 - - - - - - -'],lead='flute',har='echo',compi='bell',comp='arp',arp='0213',rate=2,cv=4,bassi='synbass',bass='0-------5-------',bv=4,drums=[{},{},HATS,HATS],crash=True,fill=FILL3)
    s.add('Dm Dm Bb C Dm F Gm A',T[4][:8],lead='square',har='third',hari='pluck',compi='stab',comp='..X...X...X...X.',cv=7,bassi='synbass',bass=O,psg='0123',pv=8,shake='x.o.',drums=[FOUR2,FOUR2],fill=FILL2)
    return s
def foundry():
    s=Song(6);G='X.xX..X.X.xX..Xx'
    B=['88 - - 87 88 - - 83 79 - - - 76 - - -','84 - - 83 84 - - 79 76 - - - 72 - - -','81 - - 80 81 - - 76 72 - - - 76 - - -','78 - - - 75 - - - 71 - 75 - 78 - - -','88 - - 87 88 - - 83 91 - - - 88 - - -','84 - 88 - 91 - - - 88 - 84 - 79 - - -','86 - 90 - 93 - - - 90 - 86 - 81 - - -','87 - - - 83 - - - 78 - 83 - 87 - 90 -']
    s.add('E5 E5 G5 A5',compi='guitar',comp=G,cv=8,centre=55,bassi='pick',bass='0.00..0.0.00..0a',drums=[FORGE,FORGE,FORGE,FORGE2],fill=FILL)
    s.add('Em Em G A Em Em C D',T[5][:8],lead='guitar',har='echo',lv=1,compi='stab',comp='X.....X.....X...',cv=8,bassi='pick',bass='0.0.7.8.0.0.75.7',psg='0.3.1.2.',pv=9,drums=[FORGE,FORGE2],fill=FILL,scoop=True)
    s.add('Am Am Em Em C D Em E7',T[5][8:],lead='guitar',har='third',hari='saw',lv=1,compi='strings',comp='pad',cv=5,bassi='pick',bass='0.00.0.00.00.05a',psg='0123',pv=8,shake='x...',drums=[ROCK2,FORGE2],fill=FILL2,scoop=True)
    s.add('Em C Am B Em C D B',B,lead='brass',har='third',hari='brass',compi='guitar',comp='X-------X-------',cv=11,centre=55,bassi='synbass',bass='0---0---0---0---',psg='024',pv=8,drums=[HALF,HALF2,HALF,FORGE2],fill=FILL)
    s.add('E5 E5 C5 D5',compi='pluck',comp='arp',arp='010210',cv=3,bassi='synbass',bass='0..0..0.0..0..0.',drums=[lanes(f='X..x..x.X..x..x.'),lanes(f='X..x..x.X..x..x.',h='..x...x...x...x.'),FORGE,FORGE2],crash=False,fill=FILL2)
    s.add('Em Em G A Em Em C D',T[5][:8],lead='guitar',har='octave',hari='brass',compi='guitar',comp='X.....X...X.....',cv=11,centre=55,bassi='pick',bass='0.0.7.8.0.0.75.7',psg='0123',pv=7,shake='x.x.',drums=[FORGE,FORGE2],fill=FILL,scoop=True)
    return s
def crown():
    s=Song(5);A='Am Am F G Am Am FM7 E7'
    B=['86 - 84 - 86 - 89 - 86 - 81 - 77 - - -','83 - 81 - 83 - 86 - 83 - 79 - 74 - - -','84 - 83 - 84 - 88 - 84 - 79 - 76 - - -','81 - 79 - 81 - 84 - 81 - 77 - 72 - - -','86 - 84 - 86 - 89 - 93 - - - 89 - - -','88 - 86 - 88 - 92 - 95 - - - 92 - - -','93 - - - 88 - - - 84 - - - 81 - - -','80 - 83 - 88 - - - - - - - . . . .']
    s.add('Am F G E7',['69 - - - 76 - - - 81 - - - - - 79 -','77 - - - 72 - - - 69 - - - - - - -','79 - - - 74 - - - 83 - - - - - 81 -','80 - - - - - - - 76 - - - . . . .'],lead='brass',har='octave',hari='brass',compi='strings',comp='pad',cv=3,bassi='pick',bass='0-------0---5---',drums=[MARCH,MARCH],fill=FILL2,scoop=True)
    s.add(A,T[6][:8],lead='saw',har='echo',compi='guitar',comp='X-------X-------',cv=12,centre=57,bassi='pick',bass='0.00.0000.00.00a',psg='01234321',pv=9,drums=[GALLOP,GALLOP2],fill=FILL2,scoop=True)
    s.add('Dm Dm Am Am F G E7 E7',T[6][8:],lead='saw',har='third',hari='saw',compi='strings',comp='pad',cv=4,bassi='pick',bass='0.00.0000.00.05a',psg='024135',pv=8,shake='x...',drums=[GALLOP,GALLOP2],fill=FILL,scoop=True)
    s.add('Dm G C F Dm E7 Am E7',B,lead='square',har='third',hari='epiano',compi='pluck',comp='arp',arp='0213',cv=3,bassi='pick',bass='0---8---5---8---',shake='o.o.x.o.',drums=[HALF,HALF2,HALF,HALF2,ROCK,ROCK,ROCK2,ROCK2],fill=FILL)
    s.add('Am F G E7',compi='brass',comp='X..x..X-....X-..',cv=5,bassi='pick',bass='0.00.0000.00.00a',drums=[MARCH,MARCH,GALLOP,GALLOP2],fill=FILL2)
    s.add(A,T[6][:8],lead='brass',har='third',hari='saw',compi='strings',comp='pad',cv=2,bassi='pick',bass='0.00.0000.00.00a',psg='01234321',pv=7,shake='x.o.',drums=[GALLOP,GALLOP2],fill=FILL2,scoop=True)
    return s
ALL=[title,cinder,tidal,storm,glacier,foundry,crown]
LEVEL=[0,0,0,0,0,0,0]                             # per-song trim, 0.75 dB steps, set from recordings
def build():
    o=[]
    for f,l in zip(ALL,LEVEL):
        s=f();d=s.render(f.__name__,l);print('%-8s'%f.__name__,s.info,*['\n    clash: '+w for w in s.warn]);o.append(d)
    return o
if __name__=='__main__':build()
