"""make art: encodes the footage with your pictures, a little rougher each time until everything fits in 4 MB"""
import subprocess,os,sys
q,s=float(os.environ.get('QUAL','3.8')),float(os.environ.get('QSCENE','2.4'))
for k in range(8):
    print(f'encoding (combat {q:.1f}, scenes {s:.1f}; higher is rougher)',flush=True)
    r=subprocess.run([sys.executable,'tools/encode.py'],env={**os.environ,'QUAL':str(q),'QSCENE':str(s)},stdout=subprocess.DEVNULL if k<0 else None).returncode
    if r==0:break
    if r!=9:raise SystemExit(r)
    q*=1.1;s*=1.1
else:raise SystemExit('too many pictures for a 4 MB ROM, even at the roughest setting')
