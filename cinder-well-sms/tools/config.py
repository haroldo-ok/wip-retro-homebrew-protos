"""Single source of truth for every prerendered set: clips, frame counts, timing, sync events."""
SFX=['none','swing','hit','hurt','whoosh','boom','clang','growl','die','coin','magic','step','creak','drink','cursor','ok','heal','fall','flame',
  # voices, one per enemy in set order, then what they are made of (engine.h swaps these in for growl / hit)
  'cry_murk','cry_spider','cry_knight','cry_wraith','cry_eye','cry_golem','cry_mimic','cry_cskull','cry_wyrm','cry_lost','cry_winter',
  'hit_soft','hit_shell','hit_metal','hit_ghost','hit_stone','hit_wood','hit_ice','warn','ally']
S={n:i for i,n in enumerate(SFX)}
IMPACT=0x80  # frame on which damage lands (flash + number)
ENEMIES=['murk','spider','knight','wraith','eye','golem','mimic','cskull','wyrm','lost','winter']
# clip: name -> (rendered_frames, used_frames, hold_vblanks, kind, {frame:event})
# kind: loop = returns to first frame; back = returns to idle frame 0; end = stays; entry = starts from own snapshot, ends on idle 0
def enemy():
    return dict(idle=(8,8,8,'loop',{}),
      appear=(7,6,8,'entry',{1:S['growl']}),
      attack=(10,9,5,'back',{1:S['growl'],3:S['whoosh'],4:S['hurt']|IMPACT}),
      strike=(9,8,5,'back',{1:S['swing'],3:S['hit']|IMPACT}),
      flare=(10,9,5,'back',{0:S['whoosh'],5:S['boom']|IMPACT}),
      guard=(10,9,5,'back',{1:S['growl'],4:S['clang']|IMPACT}),
      attack2=(12,11,5,'back',{0:S['growl'],4:S['whoosh'],6:S['hurt']|IMPACT}),
      crit=(11,10,4,'back',{0:S['swing'],3:S['swing'],5:S['boom']|IMPACT}),
      charge=(7,6,7,'back',{0:S['growl']}),
      die=(9,9,6,'end',{0:S['die']}))
SETS={e:enemy() for e in ENEMIES}
for e in('knight','golem','wyrm','winter'):SETS[e]['finish']=(16,16,7,'end',{0:S['swing'],3:S['magic'],8:S['boom'],11:S['die']})
SETS['winter']['act']=(13,12,7,'back',{0:S['growl'],4:S['boom'],7:S['magic']})
SETS['chest']=dict(idle=(6,1,30,'loop',{}),act=(8,8,6,'end',{0:S['creak'],5:S['coin']}))
SETS['altar']=dict(idle=(6,6,9,'loop',{}),act=(9,8,7,'back',{1:S['magic']}))
SETS['fount']=dict(idle=(6,6,8,'loop',{}),act=(9,8,7,'back',{0:S['drink'],3:S['magic']}))
SETS['merch']=dict(idle=(6,6,10,'loop',{}),act=(9,8,7,'back',{2:S['coin']}))
SETS['camp']=dict(idle=(6,6,7,'loop',{}),act=(9,8,7,'back',{0:S['flame'],3:S['heal']}))
SETS['mouth']=dict(idle=(6,6,10,'loop',{}),act=(9,8,7,'back',{1:S['growl'],3:S['coin']}),act2=(9,8,6,'back',{1:S['growl'],3:S['hurt']|IMPACT}))
SETS['blades']=dict(idle=(8,8,7,'loop',{}),act=(11,11,6,'end',{0:S['step'],3:S['swing'],5:S['step'],7:S['swing']}),act2=(9,9,6,'end',{0:S['step'],4:S['hurt']|IMPACT}))
for z in range(4):
    SETS[f'jun{z}']=dict(left=(4,4,8,'loop',{}),mid=(4,4,8,'loop',{}),right=(4,4,8,'loop',{}))
for z in range(4):
    SETS[f'walk{z}']=dict(act=(8,8,6,'loop',{0:S['step'],4:S['step']}))
SETS['stairs']=dict(act=(8,8,6,'loop',{0:S['whoosh']}))
SETS['title']=dict(idle=(8,8,8,'loop',{}))
SETS['rim']=dict(idle=(8,8,8,'loop',{}),act=(9,8,7,'back',{0:S['flame'],3:S['magic']}))
SETS['tonic']=dict(act=(9,9,7,'end',{1:S['drink'],5:S['heal']}))
SETS['death']=dict(act=(12,12,9,'end',{0:S['fall'],5:S['clang'],8:S['die']}))
SETS['victory']=dict(act=(10,9,8,'entry',{0:S['flame'],5:S['boom']}),idle=(8,8,8,'loop',{}))
SETS['book']=dict(idle=(6,6,9,'loop',{}),act=(10,9,7,'back',{0:S['creak'],2:S['magic']}))
SETS['cage']=dict(idle=(8,8,8,'loop',{}),act=(10,9,7,'back',{0:S['creak'],2:S['magic']}))
SETS['gamble']=dict(idle=(6,6,9,'loop',{}),act=(11,10,6,'back',{0:S['step'],3:S['step'],6:S['coin']}))
SETS['mirror']=dict(idle=(6,6,10,'loop',{}),act=(10,9,8,'back',{1:S['growl'],4:S['magic']}))
for h in range(3):SETS[f'hero{h}']=dict(idle=(8,8,8,'loop',{}))
SETS['rescue']=dict(idle=(6,6,10,'loop',{}),act=(10,10,7,'end',{0:S['magic'],3:S['clang'],6:S['flame']}))
SETS['vault']=dict(idle=(8,8,8,'loop',{}),act=(9,8,7,'back',{1:S['magic']}))
SETS['kroom']=dict(idle=(6,6,9,'loop',{}),act=(9,8,8,'back',{1:S['flame']}))
SETS['dawn']=dict(act=(14,13,11,'entry',{0:S['heal'],7:S['magic']}),idle=(6,6,10,'loop',{}))
for r in range(16): SETS[f'relic{r}']=dict(idle=(8,8,8,'loop',{}))
# your own pictures: art/<picture>/<animation>/*.png (see MODDING.md). A new folder name makes a new picture.
import os,glob
ART={}
for d in sorted(glob.glob('art/*/*/')):
    s,c=d.rstrip('/').split('/')[1:];f=sorted(glob.glob(d+'*.png'))
    if not f:continue
    if s not in SETS:
        if not os.path.isdir(f'art/{s}/idle'):raise SystemExit(f'art/{s}: a new picture needs at least the folder art/{s}/idle')
        SETS[s]={}
    old=SETS[s].get(c)
    if not old:
        if c not in('idle','act','act2'):raise SystemExit(f'{d}: a new picture can have the animations idle, act and act2')
        old=(8,8,8,'loop',{}) if c=='idle' else (8,8,7,'back',{4:S['hurt']|IMPACT} if c=='act2' else {})
    k=len(f)
    if k>24:raise SystemExit(f'{d}: at most 24 pictures')
    SETS[s][c]=(k,k,old[2],old[3],{min(a*k//old[1],k-1):e for a,e in old[4].items()});ART[s,c]=f
for s in {s for s,c in ART}:SETS[s]=dict(sorted(SETS[s].items(),key=lambda x:x[0]!='idle')) if len(SETS[s])>1 and s not in ENEMIES and 'left' not in SETS[s] else SETS[s]
