#!/usr/bin/env python3
"""Turns settings/game.ini and tables/*/table.ini into build/config.h, checking every value."""
import configparser, glob, os, re, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import layout
OUT=sys.argv[1] if len(sys.argv)>1 else 'build'
def stop(f,where,msg): sys.exit('\n*** %s, %s: %s\n'%(f,where,msg))
class Ini:
    def __init__(s,f):
        s.f=f; s.c=configparser.ConfigParser(inline_comment_prefixes=('#',),interpolation=None)
        try: s.c.read(f)
        except configparser.Error as e: sys.exit('\n*** %s\n'%e)
    def raw(s,a,k):
        if not s.c.has_section(a): stop(s.f,'[%s]'%a,'this section is missing')
        if not s.c.has_option(a,k): stop(s.f,'[%s]'%a,'"%s" is missing'%k)
        return s.c.get(a,k).strip()
    def num(s,a,k,lo,hi):
        v=s.raw(a,k)
        if not re.fullmatch(r'-?\d+',v): stop(s.f,'[%s] %s'%(a,k),'"%s" is not a whole number'%v)
        if not lo<=int(v)<=hi: stop(s.f,'[%s] %s'%(a,k),'%s is outside the allowed range %d to %d'%(v,lo,hi))
        return int(v)
    def yes(s,a,k):
        v=s.raw(a,k).lower()
        if v not in('yes','no'): stop(s.f,'[%s] %s'%(a,k),'write yes or no')
        return int(v=='yes')
    def text(s,a,k,n=8):
        v=s.raw(a,k).upper()
        if len(v)>n: stop(s.f,'[%s] %s'%(a,k),'"%s" has %d characters, the limit is %d'%(v,len(v),n))
        if re.search(r'[^A-Z0-9!\-.+<> ]',v): stop(s.f,'[%s] %s'%(a,k),'"%s" uses a character the game cannot draw'%v)
        return '"%s"'%v
    def one(s,a,k,opts):
        v=s.raw(a,k).lower()
        if v not in opts: stop(s.f,'[%s] %s'%(a,k),'"%s" should be one of: %s'%(v,', '.join(opts)))
        return v
    def points(s,a,k,top=60):           # -> digit position and amount
        v=s.num(a,k,10,99999999); p=7
        while v%10==0 and p>0: v//=10; p-=1
        while v<10 and p<7 and False: pass
        if v>top: stop(s.f,'[%s] %s'%(a,k),'use a rounder number (such as 2000, 25000 or 100000)')
        return p,v
EV=dict(loop_left=1,loop_right=2,loop=3,ramp1=4,ramp2=8,ramp=12,hole=16,bumper=32,visitor=64,lanes=128,targets=256,spinner=512,combo=1024)
def events(i,a):
    m=0
    for e in i.raw(a,'event').lower().split('+'):
        if e.strip() not in EV: stop(i.f,'[%s] event'%a,'"%s" is not an event. Use: %s'%(e.strip(),' '.join(EV)))
        m|=EV[e.strip()]
    return m
g=Ini('settings/game.ini'); h='/* generated from settings/ and tables/ - edit those files, not this one */\n'
D=lambda n,v: '#define %s %s\n'%(n,v)
P='physics'
h+='/* easy, normal, hard, tournament (as normal) */\nstatic const unsigned char set_grav[4]={%s}, set_balls[4]={%s}, set_save[4]={%s};\n'%tuple(','.join(str(x) for x in l) for l in (
  [g.num(P,'gravity_'+d,3,16) for d in('easy','normal','hard','normal')],[g.num('balls','balls_'+d,1,9) for d in('easy','normal','hard','normal')],
  [min(255,g.num('balls','ball_save_'+d,0,17)*15) or 1 for d in('easy','normal','hard','normal')]))
h+=D('VMAX',g.num(P,'max_speed',400,1400))+D('FLIP_POWER',g.num(P,'flipper_power',10,60))+D('FINE_FLIPPERS',g.yes(P,'fine_flippers'))
h+=D('BUMPER_KICK',g.num(P,'bumper_kick',0,1100))+D('SLING_KICK',g.num(P,'slingshot_kick',0,1100))+D('NUDGE',g.num(P,'nudge',0,600))+D('NUDGE_SIDE',g.num(P,'nudge_side',0,600))
lo,hi=g.num(P,'launch_min',500,1400),g.num(P,'launch_max',500,1400)
h+=D('LAUNCH_MIN',lo)+D('LAUNCH_STEP',max(0,round((hi-lo)/120)))+D('TILT_LIMIT',g.num('balls','tilt_limit',44,200))
h+=D('STORM_SECS',g.num('modes','storm_seconds',5,99))+D('HURRY_START',g.num('modes','hurry_start',20,400))+D('HURRY_DROP',g.num('modes','hurry_drop_per_second',0,20))+D('ORDER_STEP',g.num('modes','order_step',5,60))+D('BANK_HIT',g.num('modes','bank_per_hit',1,50))+D('XTRA_RAMPS',g.num('modes','ramps_for_extra_ball',1,9))
h+='/* scores: digit position, amount; and the same number as text */\n'
S={}
for k in 'slingshot target all_targets side_target_pair lane all_lanes skill_shot loop spinner inlane outlane flying_visitor hole mode_start jackpot finale_shot finale_won finale_lost'.split():
    p,v=g.points('scores',k); S[k]=v*10**(7-p); h+=D('PTS_'+k.upper(),'%d,%d'%(p,v))+D('STR_'+k.upper(),'"%d"'%S[k])
for k,m in (('bumper',20),('combo_step',6),('goal',12),('bonus_per_item',6)):
    p,v=g.points('scores',k); 
    if k=='bumper':          # grows by one base step at a time, so keep it in hundreds
        t=v*10**(7-p)
        if t%100 or t>2500: stop(g.f,'[scores] bumper','use hundreds, up to 2500')
        h+=D('BUMP_BASE',t//100); S[k]=t; continue
    if v>m: stop(g.f,'[scores] %s'%k,'this score is multiplied in the game, so it needs a rounder number (such as 1000, 5000 or 20000)')
    S[k]=v*10**(7-p); h+=D(k.upper()+'_POS',p)+D(k.upper()+'_N',v)+D(k.upper()+'_VAL',"%dUL"%S[k])
short=lambda v:'%dK'%(v//1000) if v>=1000 and v%1000==0 else str(v)
tabs=sorted(d for d in glob.glob('tables/*/') if os.path.exists(d+'table.ini'))
if not 1<=len(tabs)<=6: sys.exit('*** the tables folder needs between 1 and 6 tables')
songs={os.path.basename(f)[:-4] for f in glob.glob('music/*.txt')}
for n in('title','gameover'):
    if n not in songs: sys.exit('*** music/%s.txt is missing'%n)
h+=D('NTAB',len(tabs)); rows=[]; ramppts=set()
for n,d in enumerate(tabs):
    t=Ini(d+'table.ini'); z=[]
    lay=layout.load(d)
    for k,v in lay.sensor: z.append((v[2],v[3],v[0],v[1],layout.SENSORS[k],v[4]))
    z.sort(); h+='static const zone_t zones%d[]={%s,{255,0,0,999,0,0}};\n'%(n,','.join('{%d,%d,%d,%d,%d,%d}'%(q[4],q[2],q[3],q[0],q[1],q[5]) for q in z))
    w='words'; m='modes'; x=lambda a,k:t.text(a,k)
    ctr=lambda s:'"%s"'%s.strip('"').center(8).rstrip()
    f=[ctr(x(w,'name_1')),ctr(x(w,'name_2'))]+[x(w,k) for k in('item','two_items','hole','hole_lit','hole_prize','lanes_done','visitor','bonus')]
    f+=[x(m,k) for k in('storm_title','storm_status','storm_hint','multiball_title','multiball_status','multiball_hint')]
    kd=t.one(m,'kind',('triple','hurry','orders','bank')); f+=[x(m,'storm_tip')]
    od=[]
    for i in range(1,6):
        if kd!='orders': od.append('{0,0,""}'); continue
        q=t.raw(m,'order%d'%i).split(None,1)
        if len(q)<2 or q[0].lower() not in EV or len(q[1])>8: stop(t.f,'[modes] order%d'%i,'write an event and a text of up to 8 characters, such as: ramp1 RIBBON')
        od.append('{%d,0,"%s"}'%(EV[q[0].lower()],q[1].upper()))
    f+=[x('finale','text'),x('finale','text_2')]
    f+=['{%s,%s}'%(x('ramp1',k),x('ramp2',k)) for k in('title','tip')]
    rp=[]
    for k in('ramp1','ramp2'):
        v=t.num(k,'points',10000,90000)
        if v%10000: stop(t.f,'[%s] points'%k,'use steps of 10000')
        rp.append(v//10000); ramppts.add(v)
    f+=['{%d,%d}'%tuple(rp),'{%d,%d}'%tuple(t.num(k,'next',1,2)-1 for k in('ramp1','ramp2'))]
    f+=[str(int(t.one(m,'first',('storm','multiball'))=='multiball'))]
    for k in('main','storm','multiball','finale'):
        if t.raw('music',k) not in songs: stop(t.f,'[music] %s'%k,'there is no file music/%s.txt'%t.raw('music',k))
    f+=['{%s}'%','.join('MUS_'+t.raw('music',k).upper() for k in('main','storm','multiball','finale'))]
    H='hole'
    f+=[str(q) for q in lay.hole+lay.out]
    f+=[str(t.num(H,'out_speed',-300,300)),str(t.num(H,'out_random',0,127)),str(t.yes(H,'either_side'))]
    if int(f[-2])+1 & int(f[-2]): stop(t.f,'[hole] out_random','use 0, 1, 3, 7, 15, 31, 63 or 127')
    kind=t.one('finale','kind',('every','count','charge')); mk=events(t,'finale'); c=t.num('finale','count',1,60)
    if kind=='every': c=bin(mk).count('1')
    f+=[str(('every','count','charge').index(kind)),str(c),str(t.num('finale','seconds',10,99)),str(mk)]
    f+=['{%s}'%','.join('{%d,%d,%s}'%(events(t,'goal%d'%i),t.num('goal%d'%i,'count',1,60),x('goal%d'%i,'text')) for i in range(1,6))]
    st=[]
    for i in range(1,9):
        if not t.c.has_option('tour','stop%d'%i): break
        q=[a.strip() for a in t.raw('tour','stop%d'%i).split('|')]; xy=q[0].split()
        if len(q)!=4 or len(xy)!=2 or not all(a.isdigit() for a in xy) or max(map(len,q[1:]))>8: stop(t.f,'[tour] stop%d'%i,'write: x y | TEXT | TEXT | TEXT  (texts up to 8 characters)')
        st.append('{%s,%s,"%s","%s","%s"}'%(*xy,*[a.upper() for a in q[1:]]))
    if not st: stop(t.f,'[tour]','add at least stop1')
    f+=['zones%d'%n,str(('triple','hurry','orders','bank').index(kd)),'{%s}'%','.join(od),str(len(st)),'{%s}'%','.join(st)]; rows.append('{'+','.join(f)+'}')
h+='static const table_t tables[NTAB]={\n'+',\n'.join(rows)+'};\n'
pages=[[]]
for i,l in enumerate(open('settings/howto.txt'),1):
    l=l.rstrip('\n').rstrip().upper()
    if l.startswith('#'): continue
    if l=='---': pages.append([]); continue
    if len(l.lstrip('*'))>28 or re.search(r'[^A-Z0-9!\-.+<>* ]',l): stop('settings/howto.txt','line %d'%i,'up to 28 characters from A-Z 0-9 ! - . + < >')
    pages[-1].append(l)
    if len(pages[-1])>10: stop('settings/howto.txt','line %d'%i,'a page has room for 10 lines')
h+=D('HELP_PAGES',len(pages))+'static const char *const help[]={%s};\n'%','.join('"%s"'%l for p in pages for l in p+['']*(10-len(p)))
os.makedirs(OUT,exist_ok=True)
# score pop-ups that art.py draws as sprites, in the order the game expects
pops=[S['bumper'],S['target'],S['loop'],10000,S['combo_step'],S['jackpot']]
open(OUT+'/pops.txt','w').write(' '.join(short(v) for v in pops)); 
for v in pops:
    if len(short(v))>4: stop(g.f,'[scores]','%d is too long for a score pop-up'%v)
open(OUT+'/config.h','w').write(h); print('settings ok:',len(tabs),'tables')
