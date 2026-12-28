"""code (from ihx2sms) + sound, text, footage, tiles -> ROM. Ends with an index of what can be edited in the finished ROM
(texts, numbers, colours and where they are), which the ROM editor page reads. Banks: 250-253 index, 254-255 more text."""
import sys,re,json,os,zlib
code,out,noi=sys.argv[1:4];B=16384;INDEX=250
c=bytearray(open(code,'rb').read().ljust(4*B,b'\xff'))[:4*B]
assert c[0x7FF0:0x7FF8]==b'TMR SEGA'
sym={m[0]:int(m[1],16) for m in re.findall(r'DEF _(\w+) 0x([0-9A-Fa-f]+)',open(noi).read())}
W=json.load(open('build/content/where.json'));T=json.load(open('build/content/texts.json'));N=[]
def num(group,name,note,off,size,lo,hi,opts=None):
    N.append(dict(group=group,name=name,note=note,off=off,size=size,lo=lo,hi=hi,**({'opts':opts} if opts else {})))
for i,e in enumerate(W['enemies']):
    a=sym['enemies']+i*22
    for n,o,s,lo,hi,op,note in(('life',3,2,1,900,None,''),('damage',5,1,1,40,None,'great blows double it'),('gold',6,1,0,99,None,'0-5 more is added'),('fire',7,1,0,2,['resists','normal','weak'],'how it takes a Flare'),('armour',8,1,0,20,None,'taken off each blade strike'),
        ('trick',9,1,0,10,['acid','venom','riposte','drink','gaze','quake','eat','fire','embers','snuff','whiteout'],'its special move'),('tint',10,1,0,5,['none','frozen','rotten','burning','gilded','hollow'],'the light it is seen in'),('restless',11,1,0,1,['no','yes'],'never rests below half life')):num('enemy '+e,n,note,a+o,s,lo,hi,op)
for i,e in enumerate(('lamplighter','sexton','chandler')):
    for o,(n,lo,hi) in enumerate((('life',8,200),('might',0,30),('wit',0,20),('oil',0,20),('tonics',0,9),('heal_on_kill',0,50),('sparks',0,9))):num('hero '+e,n,'',sym['heroes']+i*7+o,1,lo,hi)
for i in range(4):num(f'level {i+1}','doors','choices before the boss',sym['level_doors']+i,1,1,7);num(f'level {i+1}','boss','',sym['level_boss']+i,1,0,len(W['enemies'])-1,W['enemies'])
for i,x in enumerate(W['nums']):num(x['place'],x['name'],x['note'],sym['num_tab']+i,1,x['lo'],x['hi'])
num('testing','every door leads to','',sym['try_room'],1,0,len(W['rooms']),['normal game']+W['rooms'])
sets=re.findall(r'#define SET_(\w+) \d+',open('src/video_data.h').read());sets=[s.lower() for s in sets if s!='N']
if os.path.exists('game/changes.json'):                  # numbers and colours changed in the ROM editor
    ch=json.load(open('game/changes.json'));by={x['group']+'/'+x['name']:x for x in N}
    for k,v in ch.get('numbers',{}).items():
        if k in by:c[by[k]['off']:by[k]['off']+by[k]['size']]=int(v).to_bytes(by[k]['size'],'little')
        else:print('note: game/changes.json has an unknown number',k)
    for k,v in ch.get('colours',{}).items():
        if k in sets:a=sym['set_pal']+16*sets.index(k);c[a:a+16]=bytes(v)
s=sum(c[:0x7FF0])&0xFFFF;c[0x7FFA]=s&255;c[0x7FFB]=s>>8;c[0x7FFF]=0x4C   # header describes (and checksums) the fixed 32K
pad=lambda b:b+b'\xff'*((-len(b))%B)
rd=lambda n:open('build/'+n,'rb').read()
text=rd('text.bin')
r=bytes(c)+pad(rd('audio.bin'))+text[:2*B]+pad(rd('streams.bin'))+rd('tiles.bin');used=len(r)
if used>INDEX*B:raise SystemExit(f'the footage is {(used-INDEX*B)//1024+1} KB too big. Raise QUAL or QSCENE a little (see the Makefile).')
tb=int(re.search(r'TILE_BANK0 (\d+)',open('src/video_data.h').read())[1]);s0=int(re.search(r'SLOT0 (\d+)',open('src/video_data.h').read())[1])
J=json.dumps(dict(v=1,clips=sym['clips'],snap=sym['set_snap'],setclip=sym['set_clip'],tiles=tb,slot0=s0,enemies=W['enemies'],rooms=W['rooms'],pics=W['pics'],sets=sets,pal=sym['set_pal'],table=6*B,banks=[6,7,254,255],texts=[p for _,p in T],numbers=N),separators=(',',':')).encode()
z=zlib.compress(J,9);ix=b'CWMOD1'+len(z).to_bytes(4,'little')+z;assert len(ix)<=4*B
r=r.ljust(INDEX*B,b'\xff')+ix.ljust(4*B,b'\xff')+text[2*B:]
assert len(r)==4<<20
print(f'{out}: ready. Footage and code use {used//1024} KB, and {(INDEX*B-used)//1024} KB are free for more');open(out,'wb').write(r)
