import re
n=dict((m[1],m[2]) for m in re.finditer(r'DEF _(\w+) (0x[0-9A-F]+)',open('gen/game.noi').read()))
open('rec/addr.h','w').write(''.join(f'#define A_{k} {n[k]}\n' for k in 'pl en sh hz gmode stage pwins ewins over wins slow frames30 bossp score'.split()))
