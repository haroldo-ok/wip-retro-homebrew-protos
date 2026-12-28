# replay the campaign; report ghost frames, dropped frames; screenshot sample ghost moments
import subprocess
N=['up','down','left','right','1','2'];nm=lambda k:'+'.join(N[i] for i in range(6) if k>>i&1) or 'none'
def go(shots):
    o=['symbols build/game.noi','run 90','tap 2'];idx=[]
    for n in range(16):
        d=open(f'build/bot{n:02d}.bin','rb').read();o+=['hold none','waituntil mode == 0 400 w1','waituntil mode == 1 400 w1']
        for j,k in enumerate(d):
            o+=['hold '+nm(k),'run 1','print ghost w1','print ringdim w1','print views_shown','print frames w1'];idx.append((n,j))
            if (n,j) in shots:o.append(f'screenshot shots/g{shots.index((n,j)):02d}.ppm')
        o+=['waituntil cleared == 1 4 w1']
    open('/tmp/g.txt','w').write('\n'.join(o))
    out=subprocess.run(['/root/.devkitsms/bin/smstest','build/boundwell.sms','/tmp/g.txt'],capture_output=True,text=True).stdout
    return idx,[int(l.split()[3]) for l in out.splitlines() if l.startswith('print:')]
idx,v=go([]);g=v[0::4];r=v[1::4];fr=v[3::4]
slips=sum(((fr[i+1]-fr[i])&255)!=1 for i in range(len(fr)-1) if idx[i][0]==idx[i+1][0])
print('ticks',len(g),'ghost',sum(g),'dim ring',sum(r),'views',v[-2],'frame slips',slips)
spans=[];i=0
while i<len(g):
    if g[i]:
        j=i
        while j<len(g) and g[j]:j+=1
        spans.append((i,j));i=j
    else:i+=1
print(len(spans),'covered stretches')
pick=[idx[(a+b)//2] for a,b in spans if b-a>6];pick=pick[::max(1,len(pick)//16)][:16]
go(pick)
