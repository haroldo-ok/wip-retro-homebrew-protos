"""Collects every T("...") in src/ and build/content/ into numbered texts -> build/text.bin (4 banks) + build/gen/*.
The console gets 0xE000 + number; a table at the start of the first bank says where each text is (2 bits bank, 14 bits place).
Also applies text changes exported from the ROM editor (game/changes.json)."""
import re,os,json,glob
os.makedirs('build/gen',exist_ok=True)
esc={'n':10,'"':34,'\\':92,"'":39}
where=json.load(open('build/content/where.json'));ch={}
if os.path.exists('game/changes.json'):ch=json.load(open('game/changes.json')).get('text',{})
order=[];num={};place={}
def plain(s):
    b='';i=0
    while i<len(s):
        if s[i]=='\\':b+=chr(esc[s[i+1]]);i+=2
        else:b+=s[i];i+=1
    return b
def do(f,t):
    def one(m):
        s=plain(m.group(1))
        assert all(c=='\n' or 32<=ord(c)<=122 or c=='~' for c in s),f'{f}: the game font cannot write this: {s}'
        if s not in num:num[s]=len(order);order.append(s)
        if f.startswith('content'):place[s]=where['text'].get(s,[['game',0,30]])+[p for p in place.get(s,[]) if p[0].startswith('src/')]
        else:
            pre=t[max(0,m.start()-240):m.start()];fn=re.findall(r'\n(?:static |SHARED |const )*(?:u8|void|u16) (\w+)\([^;\n]*\{',t[:m.start()])
            stmt=re.split(r'[;{}\n]',pre)[-1]
            lim=[1,28] if 'mitem[' in stmt else [2,30] if 'line(' in stmt else [1,max(len(s),1)] if re.search(r'put_t\(|fetch\(',stmt) or len(s)<30 and 'tell' not in stmt and 'say' not in stmt else [0,30]
            place.setdefault(s,[]).append([f'src/{f}, {fn[-1] if fn else "top"}']+lim)
        return '((const char *)0x%04X)'%(0xE000+num[s])
    return re.sub(r'\bT\("((?:[^"\\]|\\.)*)"\)',one,t)
def put(n,s):
    if not os.path.exists(n) or open(n).read()!=s:open(n,'w').write(s)
# the engine's own texts come first, so its numbers stay put when game/ changes and it need not be compiled again
for p in ['src/main.c','src/engine.h','src/rooms.c','src/meta.c']+sorted(glob.glob('build/content/content_*.h')):
    f=os.path.basename(p);put('build/gen/'+f,do(f,open(p).read()))
for k in ch:
    if k not in num:print(f'note: game/changes.json changes a text that no longer exists: "{k[:50]}"')
B=[bytearray(2*len(order)),bytearray(),bytearray(),bytearray()];seen={};table=[]
for s in order:
    b=ch.get(s,s).encode('ascii')+b'\0'
    if b not in seen:
        k=next((i for i in range(4) if len(B[i])+len(b)<=16384),None)
        if k is None:raise SystemExit('too much text: all 64 KB are full')
        seen[b]=k<<14|len(B[k]);B[k]+=b
    table.append(seen[b])
B[0][:2*len(order)]=b''.join(x.to_bytes(2,'little') for x in table)
open('build/text.bin','wb').write(b''.join(bytes(x).ljust(16384,b'\0') for x in B))
json.dump([[ch.get(s,s),place[s]] for s in order],open('build/content/texts.json','w'))
print(f'text: {len(order)} texts, {sum(map(len,B))//1024} of 64 KB')
