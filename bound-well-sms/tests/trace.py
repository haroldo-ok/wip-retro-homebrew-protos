import subprocess
N=['up','down','left','right','1','2'];nm=lambda k:'+'.join(N[i] for i in range(6) if k>>i&1) or 'none'
o=['symbols build/game.noi','run 90','tap 2'];hosts=[]
for n in range(16):
    d=open(f'build/bot{n:02d}.bin','rb').read()
    hosts.append([tuple(map(int,l.split())) for l in subprocess.check_output(['build/trace',str(n)],text=True).splitlines()])
    o+=['hold none','waituntil mode == 0 400 w1','waituntil mode == 1 400 w1']
    for k in d:o+=['hold '+nm(k),'run 1','print px','print pz','print py','print hd w1']
    o+=['waituntil cleared == 1 90 w1']
open('/tmp/tr.txt','w').write('\n'.join(o))
out=subprocess.run(['/root/.devkitsms/bin/smstest','build/boundwell.sms','/tmp/tr.txt'],capture_output=True,text=True).stdout
v=[int(l.split()[3]) for l in out.splitlines() if l.startswith('print:')];p=0
for n,h in enumerate(hosts):
    e=[tuple(v[p+4*i:p+4*i+4]) for i in range(len(h))];p+=4*len(h);best=(-1,)
    for lag in range(-3,4):
        m=next((i for i in range(5,len(h)-5) if e[i+lag]!=h[i]),len(h));best=max(best,(m,lag))
    m,lag=best;print('room',n+1,'exact for',m,'of',len(h),'ticks, lag',lag,'' if m==len(h) else (h[m-1:m+2],e[m-1+lag:m+2+lag]))
