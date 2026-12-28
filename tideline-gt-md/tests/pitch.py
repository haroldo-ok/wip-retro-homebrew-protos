import wave,numpy as np
w=wave.open('gen/solo.wav');sr=w.getframerate();m=np.frombuffer(w.readframes(w.getnframes()),np.int16).reshape(-1,2).mean(1)/32768.
s0=int(3*sr);on=(s0+np.argmax(np.abs(m[s0:])>.02))/sr;print('first note at %.2f s'%on)
want='D5:3 G5:3 B5:4 A5:2 G5:4 A5:3 F#5:3 D5:6 -:2 D5:2 E5:3 G5:3 B5:4 D6:2 B5:4'.split();N=dict(C=0,D=2,E=4,F=5,G=7,A=9,B=11)
for off in np.arange(-.05,.06,.05):
    t=0;step=7/59.92;ok=n=0
    for q in want:
        k,l=q.split(':');l=int(l)
        if k!='-':
            p=N[k[0]]+(k[1]=='#')+12*int(k[-1])-12;f0=440*2**((p-57)/12);a=int((on+off+t*step+.06)*sr);s=m[a:a+int(l*step*sr*.7)];F=np.abs(np.fft.rfft(s*np.hanning(len(s)),1<<16));fr=np.fft.rfftfreq(1<<16,1/sr)
            c=[sum(F[(fr>f0*2**(d/12)*j*.985)&(fr<f0*2**(d/12)*j*1.015)].sum() for j in(1,2,3)) for d in(-2,-1,0,1,2)];ok+=np.argmax(c)==2;n+=1
        t+=l
    print('offset %.2f: notes at the right pitch %d of %d'%(off,ok,n))
