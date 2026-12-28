import sys,wave,numpy as np
w=wave.open(sys.argv[1]);sr=w.getframerate();x=np.frombuffer(w.readframes(w.getnframes()),np.int16).reshape(-1,2).astype(float)/32768;m=x.mean(1)
print('peak',np.abs(x).max(),'clipped',(np.abs(x)>.999).mean())
for a in range(0,int(len(m)/sr),int(sys.argv[2]) if len(sys.argv)>2 else 10):
    s=m[a*sr:(a+(int(sys.argv[2]) if len(sys.argv)>2 else 10))*sr]
    if len(s)<sr:break
    F=np.abs(np.fft.rfft(s*np.hanning(len(s))))**2;f=np.fft.rfftfreq(len(s),1/sr);b=[F[(f>=l)&(f<h)].sum() for l,h in((30,150),(150,600),(600,2500),(2500,9000))];t=sum(b)+1e-9
    print(f'{a:4d}s rms {np.sqrt((s**2).mean()):.3f} peak {np.abs(s).max():.2f}  low {b[0]/t:.2f} lowmid {b[1]/t:.2f} mid {b[2]/t:.2f} high {b[3]/t:.2f}  L-R {np.sqrt(((x[a*sr:(a+10)*sr,0]-x[a*sr:(a+10)*sr,1])**2).mean()):.3f}')
