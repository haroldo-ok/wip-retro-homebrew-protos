"""Turns the plain text files in game/ into C (build/content/). Run by make; `make check` runs only this.
Every mistake it can recognise is reported as  file:line: what is wrong  and what to do about it."""
import sys,os,re,glob,json,difflib,zlib
sys.path.insert(0,'tools');from config import SETS,SFX
G='game/';OUT='build/content/'
errors=[]
def err(at,msg):errors.append(f'{at[0]}:{at[1]}: {msg}')
def near(w,opts):
    m=difflib.get_close_matches(str(w),list(opts),1,.5);return f' Did you mean "{m[0]}"?' if m else ' It can be: '+', '.join(sorted(map(str,opts)))+'.'
# ------------------------------------------------------------------ text
where={}                                   # string -> list of [place, rows, width] for the ROM editor
SMART={'\u2019':"'",'\u2018':"'",'\u201c':'"','\u201d':'"','\u2014':'-','\u2013':'-','\u2026':'...','\u00a0':' ','\t':' '}
def wrap(s,w=30):
    n=0
    for part in s.split('\n'):
        x=0;n+=1
        for word in part.split(' '):
            if x and x+1+len(word)>w:n+=1;x=len(word)
            else:x+=len(word)+(1 if x else 0)
    return n
def text(s,at,place,rows=0,width=30,subst={}):
    """checks a line of game text and returns it as a C string. rows: how many it may fill (0: paged, no limit)"""
    for a,b in SMART.items():s=s.replace(a,b)
    s=s.strip().replace('\\n','\n')
    def sub(m):
        k=m.group(1)
        if k not in subst:err(at,f'{{{k}}} means nothing here.'+(near(k,subst) if subst else ' Only plain text can go in this line.'));return ''
        return str(subst[k])
    if re.search(r'[%~]',s):err(at,'% and ~ are reserved for the game. Write "percent", or use {gold} or {name} where those are allowed.')
    s=re.sub(r'\{(\w+)\}',sub,s)
    bad=sorted({c for c in s if not(c=='\n' or 32<=ord(c)<=122 or c=='~')})
    if bad:err(at,f'the game font has no {" ".join(bad)}  (plain English letters, digits and punctuation only)')
    if not s:err(at,'this text is empty')
    if len(s)>200:err(at,f'too long: {len(s)} letters, and the most is 200. Split it into two lines.')
    for w in re.split(r'[ \n]',s):
        if len(w)>width:err(at,f'the word "{w}" is longer than a line ({width} letters)')
    if rows and wrap(s,width)>rows:err(at,f'too long: it fills {wrap(s,width)} lines of {width} letters and there is room for {rows}. Shorten "{s[:40]}..."')
    where.setdefault(s,[]).append([place,rows,width])
    return 'T("'+s.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n')+'")'
# ------------------------------------------------------------------ [section] files
class Sec(dict):pass
def sections(fn):
    out=[];cur=None;lst=None
    for n,l in enumerate(open(G+fn,encoding='utf-8'),1):
        at=(G+fn,n);l=l.rstrip()
        if not l.strip() or l.lstrip().startswith('#'):continue
        m=re.match(r'\[(.+)\]$',l.strip())
        if m:
            if any(s.name==m.group(1) for s in out):err(at,f'there are two [{m.group(1)}] sections')
            cur=Sec();cur.name=m.group(1);cur.at=at;cur.lines=[];cur.used=set();out.append(cur);continue
        if cur is None:err(at,'this comes before the first [section]');continue
        if l.lstrip().startswith('- '):cur.lines.append((l.lstrip()[2:],at));continue
        if re.match(r'\w+:$',l.strip()):continue
        m=re.match(r'\s*([\w ]+?)\s*=\s*(.*)$',l)
        if not m:err(at,'expected "name = value" or a line starting with "- "');continue
        if m.group(1) in cur:err(at,f'"{m.group(1)}" is given twice')
        cur[m.group(1)]=(m.group(2),at)
    return out
def need(s,k):
    if k not in s:err(s.at,f'[{s.name}] has no line "{k} = ..."'+(near(k,[x for x in s if x not in s.used]) if s else ''));return '',s.at
    s.used.add(k);return s[k]
def integer(s,k,lo,hi):
    v,at=need(s,k)
    if not v and at==s.at:return lo
    v=v.split('#')[0].strip()
    if not re.match(r'-?\d+$',v):err(at,f'"{k}" must be a number, not "{v}"');return lo
    v=int(v)
    if not lo<=v<=hi:err(at,f'{k} = {v} is out of range ({lo} to {hi})');return lo
    return v
def one_of(s,k,opts):
    v,at=need(s,k);v=v.strip()
    if v not in opts and (v or at!=s.at):err(at,f'"{v}" is not a {k}.'+near(v,opts));return list(opts)[0]
    return v if v in opts else list(opts)[0]
def leftovers(secs):
    for s in secs:
        for k in s:
            if k not in s.used:err(s[k][1],f'"{k}" is not something [{s.name}] understands.'+near(k,s.used))
def fixed(secs,names,fn):
    have=[s.name for s in secs]
    for n in names:
        if n not in have:err((G+fn,1),f'the section [{n}] is missing');return False
    for s in secs:
        if s.name not in names:err(s.at,f'[{s.name}] is not used by the game.'+near(s.name,names))
    return True
H=[];M=[];R=[];E=[]                        # content.h, and the parts included by main.c, rooms.c, meta.c
# ------------------------------------------------------------------ numbers
nums=[];seen=set()
def number(name,v,place,note='',lo=0,hi=255):
    H.append(f'#define N_{name.upper()} num_tab[{len(nums)}]');nums.append(dict(name=name,value=v,place=place,note=note,lo=lo,hi=hi))
NEEDED=set(re.findall(r'\bN_([A-Z_]+)\b',''.join(open(f).read() for f in('src/main.c','src/rooms.c','src/meta.c','src/engine.h'))))
for s in sections('numbers.txt'):
    for k,(v,at) in s.items():
        note=v.split('#',1)[1].strip() if '#' in v else ''
        number(k,integer(s,k,0,255),s.name,note)
        if k in seen:err(at,f'{k} appears twice')
        seen.add(k)
# ------------------------------------------------------------------ relics, heroes
RID='bell wing heart rib leech tooth glass thorn wick veil fang fist coin bottle lens knot'.split()
PAIRS=['bell+wing','heart+wick','thorn+fist','fang+lens']
sec=sections('relics.txt');nm=[];tx=[];du=[]
if fixed(sec,RID+PAIRS,'relics.txt'):
    by={s.name:s for s in sec}
    for k in RID:
        s=by[k];v,at=need(s,'name');nm.append(text(v,at,f'relic {k}, name',1,27));sub={}
        if 'power' in s:p=integer(s,'power',0,99);sub={'power':p};number('relic_'+k,p,'relics','strength of '+v,0,99)
        v,at=need(s,'text');tx.append(text(v,at,f'relic {k}, what it does',2,30,sub))
    for k in PAIRS:v,at=need(by[k],'text');du.append(text(v,at,f'relic pair {k}'))
leftovers(sec)
arr=lambda t,n,x:f'{t} {n}[] = {{\n\t'+',\n\t'.join(x)+',\n};'
M+=[arr('const char *const','relic_name',nm),arr('const char *const','relic_text',tx),arr('const char *const','duo_text',du)]
sec=sections('heroes.txt');HERO=['lamplighter','sexton','chandler'];hn=[];ht=[];hs=[]
if fixed(sec,HERO,'heroes.txt'):
    for k in HERO:
        s=next(x for x in sec if x.name==k)
        a=[integer(s,'life',8,200),integer(s,'might',0,30),integer(s,'wit',0,20),integer(s,'oil',0,20),integer(s,'tonics',0,9),integer(s,'heal_on_kill',0,50),integer(s,'sparks',0,9)]
        v,at=need(s,'name');hn.append(text(v,at,f'hero {k}, name',1,28));v,at=need(s,'text')
        hs.append('{ '+', '.join(map(str,a))+' }');ht.append(text(v,at,f'hero {k}, description',3))
leftovers(sec)
M.append(arr('const hero_t','heroes',hs));E+=[arr('static const char *const','hname',hn),arr('static const char *const','htext',ht)]
# ------------------------------------------------------------------ enemies
FOOT=['murk','spider','knight','wraith','eye','golem','mimic','cskull','wyrm','lost','winter'];BUILTIN=FOOT
TRICK=['acid','venom','riposte','drink','gaze','quake','eat','fire','embers','snuff','whiteout']
TINT=['none','frozen','rotten','burning','gilded','hollow']
sec=sections('enemies.txt');EN=[s.name for s in sec];rows=[];best=[]
if EN[:11]!=BUILTIN:err((G+'enemies.txt',1),'the first 11 enemies must stay, in this order: '+', '.join(BUILTIN)+'. Change them freely, and add new ones after them.')
if len(EN)>19:err(sec[19].at,'there can be 19 enemies at most')
for s in sec:
    if not re.match(r'[a-z]\w*$',s.name):err(s.at,'an enemy id is one lower-case word')
    p=f'enemy {s.name}';v,at=need(s,'name');n=text(v,at,p+', name',1,16)
    a=[n,'SET_'+one_of(s,'picture',FOOT).upper(),integer(s,'life',1,900),integer(s,'damage',1,40),integer(s,'gold',0,99),['resists','normal','weak'].index(one_of(s,'fire',['normal','weak','resists'])),
       integer(s,'armour',0,20),'TK_'+one_of(s,'trick',TRICK).upper(),TINT.index(one_of(s,'tint',TINT)),1 if one_of(s,'restless',['no','yes'])=='yes' else 0]
    v,at=need(s,'intro');a.append(text(v,at,p+', first meeting'))
    for k,w in(('blow','before a blow'),('windup','winding up'),('rest','resting'),('special','before its trick')):v,at=need(s,k);a.append(text(v,at,f'{p}, {w}',3))
    v,at=need(s,'bestiary');best.append(text(v,at,p+', bestiary',4));rows.append('{ '+', '.join(map(str,a))+' }')
leftovers(sec)
H.append('enum { '+', '.join('E_'+e.upper() for e in EN)+', E_N };');H.append('enum { '+', '.join('TK_'+e.upper() for e in TRICK)+' };')
M.append(arr('const enemy_t','enemies',rows));E.append(arr('static const char *const','trick',best))
# ------------------------------------------------------------------ levels
sec=sections('levels.txt');LV=[f'level {i}' for i in range(1,5)];doors=[];boss=[];intro=[];foe=[];walk=[]
if fixed(sec,LV,'levels.txt'):
    for i,k in enumerate(LV):
        s=next(x for x in sec if x.name==k);doors.append(integer(s,'doors',1,7));v,at=need(s,'boss')
        if v.strip() not in EN:err(at,f'there is no enemy "{v}".'+near(v,EN));v='murk'
        boss.append('E_'+v.strip().upper());v,at=need(s,'foes');f=[x.strip() for x in v.split(',') if x.strip()]
        for x in f:
            if x not in EN:err(at,f'there is no enemy "{x}".'+near(x,EN))
        if not f:err(at,'a level needs at least one foe')
        foe.append(f);v,at=need(s,'intro');intro.append(text(v,at,f'{k}, arriving'))
        if not s.lines:err(s.at,f'[{k}] needs at least one "- " line under walk:')
        walk.append([text(x,a,f'{k}, corridor',4) for x,a in s.lines])
leftovers(sec)
M+=['const u8 level_doors[] = { '+', '.join(map(str,doors))+' };','const u8 level_boss[] = { '+', '.join(boss)+' };']
for i in range(len(foe)):
    R.append(f'static const u8 foes{i}[] = {{ '+', '.join('E_'+x.upper() for x in foe[i])+' };');R.append(arr('static const char *const',f'walk{i}',walk[i]))
R+=['static const u8 *const foes[] = { foes0, foes1, foes2, foes3 }; static const u8 foes_n[] = { '+', '.join(str(len(x)) for x in foe)+' };',
    'static const char *const *const walk_txt[] = { walk0, walk1, walk2, walk3 }; static const u8 walk_n[] = { '+', '.join(str(len(x)) for x in walk)+' };',arr('static const char *const','zone_txt',intro)]
# ------------------------------------------------------------------ story
sec=sections('story.txt');ST={'keeper story':('story',E,{}),'keeper advice':('talk',E,{}),'welcome back':('back',E,{}),'deaths':('last',E,{}),'enemy falls':('gone',M,{'gold':'%','name':'~'}),'journal':('page_txt',E,{})}
if fixed(sec,list(ST),'story.txt'):
    for s in sec:
        if s.name not in ST:continue
        n,f,sub=ST[s.name];x=[]
        for i,(t,a) in enumerate(s.lines):
            c=text(t,a,f'{s.name}, line {i+1}',0,30,sub)
            if s.name=='enemy falls' and c.count('%')>1:err(a,'use {gold} once')
            if s.name=='deaths':where.pop(json.loads('"'+c[3:-2]+'"'),0);c=c[:-2]+'\\nCinders kept: @%\\nSCORE %")';where[json.loads('"'+c[3:-2].replace("\\'","'")+'"')]=[[f'deaths, line {i+1}',0,30]]
            x.append(c)
        if s.name=='journal' and len(x)!=6:err(s.at,f'the journal has exactly 6 pages, and this has {len(x)}')
        if not x:err(s.at,f'[{s.name}] needs at least one line')
        f.append(arr('const char *const' if f is M else 'static const char *const',n,x));H.append(f'#define {n.upper()}_N {len(x)}')
# ------------------------------------------------------------------ rooms: a small language, compiled to C
VARS={'level':'(zone + 1)','door':'room_no','gold':'gold','life':'hp','maxlife':'maxhp','might':'might','wit':'wit','oil':'oil','maxoil':'maxoil','tonics':'tonics','luck':'luck','kills':'kills','hero':'hero',
 'crown':'crown','robbed':'robbed','returned':'returned','mouth':'mouth','debt':'debt','borrowed':'borrowed','paid':'paid','pedlar':'pedlar','journal':'journal','respect':'respect','wisp':'wisp','tam':'tam'}
BITS={'met_tam':16,'saw_bedroom':1};READONLY={'level','door','hero','kills'}
memo=[];used_memo={}
PICS=[s for s in SETS if not s.startswith(('jun','walk','relic')) and s not in('stairs','title','tonic','death','victory','dawn')]
class Room:pass
class Line:pass
def tree(lines,at0):
    """indentation -> nested blocks"""
    root=[];stack=[(-1,root)]
    for n,l in lines:
        ind=len(l)-len(l.lstrip(' '));o=Line();o.at=(at0,n);o.s=l.strip();o.kids=[]
        if '\t' in l[:len(l)-len(l.lstrip())]:err(o.at,'use spaces, not tabs, to indent')
        while ind<=stack[-1][0]:stack.pop()
        stack[-1][1].append(o);stack.append((ind,o.kids))
    return root
class Gen:
    def __init__(g,r):g.r=r;g.locals=set();g.o=[];g.t=1;g.loop=0;g.tmp=0;g.gives=any(l.lstrip().startswith('give gold') for _,l in r.body)
    def p(g,s):g.o.append('\t'*g.t+s)
    def expr(g,s,at,assign=False):
        out='';i=0;s=re.sub(r'(\w+)\s*/\s*(\d+)',lambda m:g.half(m,at),s)
        toks=re.findall(r'\s+|\d+|[A-Za-z_]\w*|==|!=|<=|>=|<<|>>|[-+*<>()&]|.',s);k=0
        while k<len(toks):
            t=toks[k];k+=1
            if t.isspace():out+=' '
            elif t.isdigit():
                if int(t)>999:err(at,f'{t} is too big (999 at most)')
                out+=t
            elif t in('and','or','not'):out+={'and':'&&','or':'||','not':'!'}[t]
            elif t=='carrying':
                while k<len(toks) and toks[k].isspace():k+=1
                w=toks[k] if k<len(toks) else '';k+=1
                if w not in RID:err(at,f'"carrying" needs a relic id.'+near(w,RID))
                out+=f'(HAS(R_{w.upper()}) != 0)'
            elif t in g.locals:out+='v_'+t
            elif t in VARS:out+=VARS[t]
            elif t in BITS:out+=f'(been & {BITS[t]})'
            elif re.match(r'[A-Za-z_]',t):
                if t not in used_memo:used_memo[t]=[at,False]
                if t not in memo:memo.append(t)
                out+=f'memo[M_{t.upper()}]'
            elif t in('==','!=','<=','>=','<<','>>') or t in '-+*<>()&':out+=t
            elif t=='=':err(at,'to compare, write == (two equals signs)')
            else:err(at,f'I do not understand "{t}" in "{s}"')
        try:compile(re.sub(r'&&|\|\|','+',out).replace('!=','==').replace('!','-'),'x','eval')
        except SyntaxError:err(at,f'"{s.strip()}" is not a complete condition or sum')
        return out.strip()
    def half(g,m,at):
        k={'2':1,'4':2,'8':3}.get(m.group(2))
        if not k:err(at,'only /2, /4 and /8 are quick enough for the console')
        return f'({m.group(1)} >> {k or 1})'
    def txt(g,s,at,rows=0,width=30):
        if '{gold}' in s and not g.gives:err(at,'{gold} is the amount from "give gold", and this room never gives any')
        return text(s,at,f'room {g.r.id}',rows,width,{'gold':'%'})
    def chance(g,s,at):
        s=s.strip().rstrip('%');m=re.match(r'(\d+)\s*\+\s*(\d+)\s*\*\s*wit$',s)
        if m:return f'skill({m.group(1)}, {m.group(2)})'
        return f'pct({s})' if s.isdigit() else f'pct((u8)({g.expr(s,at)}))'
    def words(g,cmd,rest,at):               # say / tell
        return g.txt(rest,at)
    def block(g,L):
        prev=None;i=0;n0=len(g.o)
        while i<len(L):
            l=L[i];i+=1;s,at=l.s,l.at;blk=s.endswith(':') and bool(l.kids)
            w=s.split(' ',1)[0].rstrip(':');rest=s[len(w):].strip()
            if l.kids and not blk and not s.endswith(':'):err(l.kids[0].at,'this line is indented too far (or the line above should end with a colon)')
            m=re.match(r'(say|tell) one of:$',s)
            if m:
                x=[]
                for k in l.kids:
                    if not k.s.startswith('- '):err(k.at,'each choice of text starts with "- "');continue
                    x.append(g.txt(k.s[2:],k.at))
                if not x:err(at,'"one of:" needs lines below it, starting with "- "');continue
                g.tmp+=1;g.p(f'{{ static const char *const t[] = {{ {", ".join(x)} }}; {w}(t[pick_n({len(x)})]); }}');prev=None;continue
            if w in('say','tell'):
                if not rest:err(at,f'"{w}" what?')
                else:g.p(f'{w}({g.txt(rest,at)});')
                prev=None;continue
            if w=='choose':
                g.choose(l);prev=None;continue
            if s.rstrip(':') in('else','otherwise'):
                if prev!='if':err(at,'"else:" must follow an if, chance, coin toss or one in')
                g.p('else {');g.t+=1;g.block(l.kids);g.t-=1;g.p('}');prev=None;continue
            head=None
            if w=='if' or s.startswith('else if '):
                c=s.rstrip(':');e=c.startswith('else ')
                if e and prev!='if':err(at,'"else if" must follow an if')
                head=('else ' if e else '')+f'if ({g.expr(c.split("if ",1)[1],at)}) {{'
            elif w=='chance':head=f'if ({g.chance(rest.rstrip(":"),at)}) {{'
            elif s.rstrip(':')=='coin toss':head='if (rnd(2)) {'
            elif re.match(r'one in \d+:?$',s):head=f'if (rnd({int(s.rstrip(":").split()[2])}) == 0) {{'
            if head:
                if not s.endswith(':') or not l.kids:err(at,'this needs a colon at the end, and indented lines below it')
                g.p(head);g.t+=1;g.block(l.kids);g.t-=1;g.p('}');prev='if';continue
            prev=None
            if w=='repeat':
                g.loop+=1;g.p('for (;;) {');g.t+=1;g.block(l.kids);g.t-=1;g.p('}');g.loop-=1;continue
            if s in('leave','again'):
                if not g.loop:err(at,f'"{s}" only works inside repeat:')
                g.p({'leave':'break;','again':'continue;'}[s]);continue
            if s=='done':g.p('return 1;');continue
            g.simple(w,rest,at)
    def amount(g,s,at):
        m=re.match(r'(\d+)\s*-\s*(\d+)$',s)
        if m and int(m.group(1))<int(m.group(2)):return f'(u8)({m.group(1)} + rnd({int(m.group(2))-int(m.group(1))+1}))'
        e=g.expr(s,at) if s else (err(at,'how much?') or '0');return e if e.isdigit() else f'(u8)({e})'
    def simple(g,w,rest,at):
        r=rest.split();a=r[0] if r else '';b=' '.join(r[1:]);dirty=' hud_dirty = 1;'
        if w in('give','take','fill') and not a:err(at,f'"{w}" what?');return
        if w=='give':
            if a=='relic':g.p('give_relic();')
            elif a=='tonic':g.p('add_tonic();')
            elif a=='gold':g.p(f'arg_n[0] = add_gold({g.amount(b,at)});')
            elif a=='oil':g.p(f'add_oil({g.amount(b,at)});')
            elif a in('might','wit','luck','maxoil','maxlife'):g.p(f'{VARS[a]} += {g.amount(b,at)};{dirty}')
            else:err(at,f'I cannot give "{a}".'+near(a,['relic','tonic','gold','oil','might','wit','luck','maxoil','maxlife']))
        elif w=='take':
            n=g.amount(b,at) if a!='tonic' else '1'
            if a=='maxlife':g.p(f'lose_max({n});')
            elif a in('gold','oil','luck'):g.p(f'{a} = {a} > {n} ? {a} - {n} : 0;{dirty}')
            elif a=='tonic':g.p(f'if (tonics) --tonics;{dirty}')
            elif a in('might','wit'):g.p(f'{a} -= {n};{dirty}')
            else:err(at,f'I cannot take "{a}".'+near(a,['tonic','gold','oil','might','wit','luck','maxlife']))
        elif w=='fill' and a=='oil':g.p(f'oil = maxoil;{dirty}')
        elif w=='heal':g.p(f'heal({g.amount(rest,at)}); sfx(SFX_HEAL);')
        elif w=='hurt':g.p(f'harm({g.amount(rest,at)}); sfx(SFX_HURT); if (!alive()) return 0;')
        elif w=='hit':
            m=re.match(r'(.+?) with (act2?)$',rest)
            if not m:err(at,'write it like this: hit 8 with act2');return
            g.clip(m.group(2),at);g.p(f'imp_who = 1; imp_val = {g.amount(m.group(1),at)}; act(CL_{m.group(2).upper()}); idle(); wait(20); if (!alive()) return 0;')
        elif w=='set':
            m=re.match(r'(\w+)\s*=\s*(.+)$',rest)
            if not m:err(at,'write it like this: set name = value');return
            v,x=m.groups();e=g.expr(x,at)
            if v in READONLY:err(at,f'"{v}" can be read but not changed')
            elif v in g.locals:g.p(f'v_{v} = {e};')
            elif v in VARS:g.p(f'{VARS[v]} = {e};{dirty}')
            elif v in BITS:g.p(f'if ({e}) been |= {BITS[v]}; else been &= ~{BITS[v]};')
            else:
                if v not in memo:memo.append(v)
                used_memo[v]=[at,True];g.p(f'memo[M_{v.upper()}] = {e};')
        elif w=='let':
            m=re.match(r'(\w+)\s*=\s*(.+)$',rest)
            if not m:err(at,'write it like this: let name = value');return
            if m.group(1) in VARS or m.group(1) in BITS:err(at,f'"{m.group(1)}" already means something. Pick another name.')
            e=g.expr(m.group(2),at);g.locals.add(m.group(1));g.p(f'v_{m.group(1)} = {e};')
        elif w=='roll':
            if len(r)<2:err(at,'write it like this: roll name 30');return
            c=g.chance(b,at);g.locals.add(a);g.p(f'v_{a} = {c};')
        elif w=='fight':
            m=re.match(r'(\w+)( hard)?( for (reward|relic|nothing))?$',rest)
            if not m or m.group(1) not in EN:err(at,f'write it like this: fight mimic for relic  (or: for reward, for nothing).'+near(m.group(1) if m else a,EN));return
            k=m.group(4) or 'reward';fc={'reward':'FC_ROOM','relic':'FC_MIMIC','nothing':'FC_NOTHING'}[k]
            g.p(f'fctx = {fc}; if (!fight(E_{m.group(1).upper()}, {1 if m.group(2) else 0})) return 0; {dict(reward="after_b(); ",relic="give_relic(); ",nothing="")[k]}return 1;')
        elif w=='play':
            if a not in('act','act2'):err(at,'write: play act');return
            g.clip(a,at);g.p(f'imp_who = 2; act(CL_{a.upper()}); idle();')
        elif w=='picture':g.p(f'show(SET_{g.pic(a,at).upper()});')
        elif w=='wait':g.p(f'wait({g.amount(rest,at)});')
        elif w=='sound':
            if a not in SFX[1:]:err(at,f'there is no sound "{a}".'+near(a,SFX[1:]));return
            g.p(f'sfx(SFX_{a.upper()});')
        elif w=='meet':
            if a not in('wisp','tam'):err(at,'you can meet wisp or tam');return
            g.p(f'join(ALLY_{a.upper()});')
        elif w=='page':
            if a!='next' and a not in list('123456'):err(at,'write: page next, or page 1 to page 6');return
            g.p(f'find_page({0 if a=="next" else int(a)-1});')
        elif w=='code':g.p(rest)
        else:err(at,f'I do not know the word "{w}".'+near(w,['say','tell','choose','if','else','chance','coin toss','one in','repeat','leave','again','done','give','take','fill','heal','hurt','hit','set','let','roll','fight','play','picture','wait','sound','meet','page','code']))
    def pic(g,a,at):
        if a not in PICS:err(at,f'there is no picture "{a}".'+near(a,PICS));return 'camp'
        g.r.cur=a;return a
    def clip(g,c,at):
        if g.r.cur and c not in SETS[g.r.cur]:err(at,f'the picture "{g.r.cur}" has no animation "{c}". It has: '+', '.join(SETS[g.r.cur]))
    def choose(g,l):
        g.tmp+=1;x=f'c{g.tmp}';opts=[]
        for k in l.kids:
            if not k.s.startswith('* '):err(k.at,'inside choose: every option starts with "* "');continue
            t=k.s[2:].strip();cond=None;m=re.match(r'when (.+?): (.+)$',t)
            if m:cond=g.expr(m.group(1),k.at);t=m.group(2)
            opts.append((cond,g.txt(t,k.at,1,28),k))
        if len(opts)<2:err(l.at,'choose: needs at least two options ("* Text")');return
        if len(opts)>9:err(l.at,'at most 9 options fit');return
        g.p('{');g.t+=1
        if any(c for c,_,_ in opts):
            g.p(f'u8 {x}, n = 0, w[{len(opts)}];')
            for i,(c,t,_) in enumerate(opts):g.p((f'if ({c}) ' if c else '')+f'{{ mitem[n] = {t}; w[n++] = {i}; }}')
            g.p(f'm_id = {g.r.bot}; {x} = w[menu(n)];')
        else:
            g.p(f'u8 {x}; '+' '.join(f'mitem[{i}] = {t};' for i,(_,t,_) in enumerate(opts)));g.p(f'm_id = {g.r.bot}; {x} = menu({len(opts)});')
        for i,(_,_,k) in enumerate(opts):
            g.p(('else ' if i else '')+(f'if ({x} == {i}) ' if i<len(opts)-1 else '')+'{');g.t+=1;cur=g.r.cur;g.block(k.kids);g.r.cur=cur;g.t-=1;g.p('}')
        g.t-=1;g.p('}')
rooms=[]
for f in sorted(glob.glob(G+'rooms/*.txt')):
    b=os.path.basename(f)[:-4];r=Room();r.file=f;r.id=re.sub(r'^\d+-','',b).replace('-','_');r.hints=[];r.h={};r.body=[];r.cur=None;body=False;r.at=(f,1)
    if b.startswith('_'):continue
    if not re.match(r'\d+-[a-z][a-z0-9_-]*$',b):err(r.at,'name the file like 20-kitchen.txt: a number, a dash, one lower-case word');continue
    for n,l in enumerate(open(f,encoding='utf-8'),1):
        l=l.rstrip()
        if not l.strip() or l.lstrip().startswith('#'):continue
        if l.strip()=='---':body=True;continue
        if body:r.body.append((n,l));continue
        m=re.match(r'([a-z ]+):\s*(.*)$',l)
        if not m or m.group(1) not in('map name','picture','hint','bot','appears when','secret','code'):err((f,n),f'this is not a room setting (the room itself starts after a line with ---).'+near(l.split(':')[0],['map name','picture','hint','bot','appears when','secret','code']));continue
        if m.group(1)=='hint':r.hints.append((m.group(2),(f,n)))
        else:r.h[m.group(1)]=(m.group(2),(f,n))
    r.secret=r.h.get('secret',('no',0))[0]=='yes';r.bot=int(r.h['bot'][0]) if 'bot' in r.h and r.h['bot'][0].isdigit() else 63;rooms.append(r)
rooms.sort(key=lambda r:r.secret);ids=[r.id for r in rooms]
for x in('fight','camp','ice','vault','bedroom'):
    if x not in ids:err((G+'rooms',0),f'the {x} room is missing, and the game needs it (you can change what is in it)')
if len(set(ids))<len(ids):err((G+'rooms',0),'two rooms have the same name: '+', '.join(sorted({x for x in ids if ids.count(x)>1})))
funcs=[]
for r in rooms:
    if not r.secret:
        if 'map name' not in r.h:err(r.at,'the room needs a line "map name: MARKED: ..." (shown when the player has a map)');r.h['map name']=('x',r.at)
        if len(r.hints)<3:err(r.at,f'the room needs at least 3 "hint:" lines (what you notice at its door), and has {len(r.hints)}')
        r.name=text(*r.h['map name'],f'room {r.id}, on the map',1,30);r.ht=[text(t,a,f'room {r.id}, at the door',2) for t,a in r.hints]
    if 'code' in r.h:r.fn=r.h['code'][0];continue
    r.fn='room_'+r.id;g=Gen(r)
    if 'picture' not in r.h:err(r.at,'the room needs a line "picture: ..."');continue
    pic=g.pic(*r.h['picture'])
    if not r.body:err(r.at,'nothing happens in this room: after the settings, write a line with --- and then the room')
    g.p(f'show(SET_{pic.upper()});');g.block(tree(r.body,r.file))
    if g.o and not g.o[-1].strip().startswith('return'):g.p('return 1;')
    decl=['\ts16 '+', '.join('v_'+v+' = 0' for v in sorted(g.locals))+';'] if g.locals else []
    funcs.append(f'static u8 {r.fn}(void) {{          /* {r.file} */\n'+'\n'.join(decl+g.o)+'\n}')
if len(memo)>8:err((G+'rooms',0),'the rooms remember more than 8 things of their own: '+', '.join(memo))
for v in memo:
    if not used_memo[v][1]:err(used_memo[v][0],f'"{v}" is never set anywhere.'+near(v,list(VARS)+list(BITS)+[m for m in memo if used_memo[m][1]]))
for i,v in enumerate(memo):H.append(f'#define M_{v.upper()} {i}')
pub=[r for r in rooms if not r.secret]
if len(pub)<5:err((G+'rooms',0),'at least 5 rooms (not counting secret ones) are needed to fill three doors')
H.append('enum { '+', '.join('T_'+r.id.upper() for r in pub)+', T_N, '+', '.join('T_'+r.id.upper()+(' = T_N' if i==0 else '') for i,r in enumerate(x for x in rooms if x.secret))+', T_ALL };')
if not errors:
    for r in pub:R.append(arr('static const char *const','hint_'+r.id,r.ht))
    R+=['static const char *const *const hints[] = { '+', '.join('hint_'+r.id for r in pub)+' }; static const u8 hints_n[] = { '+', '.join(str(len(r.ht)) for r in pub)+' };',arr('static const char *const','room_name',[r.name for r in pub])]
    R2=[f'static u8 {r.fn}(void);' for r in rooms if 'code' in r.h]+funcs+['static u8 (*const rooms[T_ALL])(void) = { '+', '.join(r.fn for r in rooms)+' };']
class _B:body=[];id='doors';cur=None
al=[]
for r in pub:
    if 'appears when' in r.h:al.append(f'\tif (t == T_{r.id.upper()}) return {Gen(_B).expr(*r.h["appears when"])};')
for n in sorted(NEEDED):
    if n.lower() not in {x['name'] for x in nums} and n!='FIELDS':err((G+'numbers.txt',1),f'"{n.lower()} = ..." is missing')
if errors:
    print(f'\n{len(errors)} thing{"s" if len(errors)>1 else ""} to fix in game/:\n');print('\n'.join('  '+e for e in errors[:25]));print();sys.exit(1)
R2.append('static u8 allowed(u8 t) {           /* "appears when" */\n'+'\n'.join(al)+'\n\t(void)t; return 1;\n}')
M.insert(0,arr('const u8','num_tab',[f'{x["value"]} /* {x["name"]} */' for x in nums]))
H.append('#define ROOM_IDS '+', '.join('"'+r.id+'"' for r in rooms));H.append('#define SET_NAMES '+', '.join('"'+s+'"' for s in SETS))
tag=zlib.crc32(repr((ids,memo,EN)).encode())%250+1
H.append(f'#define RUN_TAG {tag}                    /* a run suspended in a differently built game is not resumed */')
os.makedirs(OUT,exist_ok=True)
def put(n,s):
    s='/* made from game/ by tools/content.py: do not edit */\n'+s+'\n'
    if not os.path.exists(OUT+n) or open(OUT+n).read()!=s:open(OUT+n,'w').write(s)
put('content.h','\n'.join(H));put('content_main.h','\n'.join(M));put('content_tables.h','\n'.join(R));put('content_rooms.h','\n'.join(R2));put('content_meta.h','\n'.join(E))
json.dump(dict(text=where,nums=nums,enemies=EN,rooms=ids,pics=[r.h['picture'][0] if 'picture' in r.h else dict(fight='jun0',pedlar='merch',vault='vault').get(r.id,'jun0') for r in rooms]),open(OUT+'where.json','w'))
open(OUT+'ok','w').write('')
print(f'game/ is fine: {len(rooms)} rooms, {len(EN)} enemies, {sum(len(v) for v in where.values())} texts, {len(nums)} numbers')
