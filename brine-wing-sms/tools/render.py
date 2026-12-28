"""Render the PSG streams to WAV (SN76489 model) for previewing and level checks."""
import sys,wave,numpy as np; sys.path.insert(0,'tools'); import music
SR=44100; VT=[0 if i==15 else 10**(-i*2/20) for i in range(16)]
def render(b,loops=1):
    per=[1]*3; vol=[15]*4; nz=4; ph=[0.]*3; lf=0x8000; nph=0.; out=[]; lt=0; k=0; f=0; tr=[]
    n=SR/60; acc=0
    while True:
        c=b[k]; k+=1
        if c==0: break
        if c==1: continue
        if 0x38<=c<0x40: w=c-0x37
        else:
            if c&0x80:
                ch=(c>>5)&3; lt=ch
                if c&0x10: vol[ch]=c&15
                elif ch==3: nz=c&7; lf=0x8000
                else: per[ch]=per[ch]&0x3F0|c&15
            else: per[lt]=per[lt]&15|(c&63)<<4
            continue
        for _ in range(w):
            acc+=n; m=int(acc); acc-=m; t=np.arange(1,m+1); s=np.zeros(m)
            for ch in range(3):
                fr=3579545/32/max(1,per[ch])/SR; p=ph[ch]+t*fr; s+=np.where(p%1<.5,1,-1)*VT[vol[ch]]; ph[ch]=p[-1]%1
            fr=3579545/32/(16<<(nz&3))/SR*1; p=nph+t*fr; ix=p.astype(int); bits=[]
            for _ in range(ix[-1]+1):
                bits.append(lf&1); fb=((lf^(lf>>3))&1) if nz&4 else lf&1; lf=lf>>1|fb<<15
            s+=(np.array(bits)[ix]*2-1)*VT[vol[3]]*.8; nph=p[-1]-ix[-1]
            out.append(s); tr.append((tuple(per),tuple(vol)))
    return np.concatenate(out),tr
if __name__=='__main__':
    allw=[]
    for k,v in music.songs().items():
        a,tr=render(v); lv=[np.mean([VT[t[1][c]] for t in tr]) for c in range(4)]
        print('%-6s %5d bytes %5.1fs  levels bass %.2f lead %.2f voice2 %.2f drums %.2f peak %.2f'%(k,len(v),len(a)/SR,*lv,abs(a).max()))
        if k in('INTRO','S3','S4','S5','S7','FINAL'):
            # simple console-like smoothing
            allw+=[a[:SR*(40)],np.zeros(SR//2)]
    a=np.concatenate(allw)
    w=wave.open('out/music.wav','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((a/4.2*30000).astype('<i2').tobytes()); w.close()
