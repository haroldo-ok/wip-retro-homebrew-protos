import sys,os,subprocess
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,'tools');from config import SETS
os.makedirs('build/frames',exist_ok=True)
only=sys.argv[1:]
jobs=[(s,c,v[0]) for s,cs in SETS.items() for c,v in cs.items() if not os.path.exists(f'build/frames/{s}_{c}.raw') or s in only or f'{s}:{c}' in only]
print(sum(j[2] for j in jobs),'frames')
with ThreadPoolExecutor(2) as ex:list(ex.map(lambda j:subprocess.check_call(['build/render',j[0],j[1],str(j[2]),f'build/frames/{j[0]}_{j[1]}.raw']),jobs))
print('done')
