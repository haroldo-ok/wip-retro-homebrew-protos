"""Leviadrift trailer: real captured play + the game's own art, tunes and effects. usage: trailer.py stills|a|b|audio"""
import sys,os,csv,subprocess,numpy as np,cv2
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R); sys.path.insert(0,'tools')
import art,music,scenes
W,H=1920,1080
def pal(p): return np.array([[(v&3)*85,(v>>2&3)*85,(v>>4&3)*85] for v in p],np.uint8)
G=lambda *a:[art.rgb(*c) for c in a]
HEAD=G((0,0,0),(0,0,2),(1,1,3),(3,3,3))
ALIVE=pal(HEAD+G((0,0,1),(0,0,1),(0,1,1),(0,1,2),(0,2,2),(1,2,3),(1,3,3),(2,3,3),(3,3,0),(3,2,0),(3,3,1),(3,3,3)))
LP=pal(HEAD+G((0,0,1),(0,0,1),(0,1,1),(0,1,2),(0,2,2),(1,2,2),(1,3,3),(2,3,3),(3,2,0),(3,0,1),(3,1,2),(3,3,3)))
FONT=art.font()
def up(a,k): return np.repeat(np.repeat(a,k,0),k,1)
# (source, first frame, length, caption, layout)
NAMES=["MURMUR THE ELDER","PALE HESPER","OLD BARNACLE","THORNBACK QUILL","THE HOLLOW TWINS","GRAND OSSUARY"]
CL=[('I',130,288,"SIX BEASTS|OLDER THAN WORLDS",'story'),('I',424,288,"SILENCED",'story'),
 ('I',930,96,None,'logo'),
 ('0',140,192,"SKIM THEIR HIDES",'g'),('1',150,96,"BREAK EVERY SEAL",'g'),('1',246,96,"TURN IN A HEARTBEAT",'g'),
 ('1',425,192,None,'panel'),
 ('2',120,96,"SONAR PULSE",'g'),('3',140,96,"DODGE THE SWARM",'g'),('4',140,96,"THREAD THE GAPS",'g')]
for l,s in zip('012345',(515,600,380,450,345,560)): CL.append((l,s,48,NAMES[int(l)],'name'))
CL+=[('5',400,96,"OUTRUN EVERYTHING",'g'),('4',500,96,"OUTRUN EVERYTHING",'g2'),('4',640,192,"FREE THEM",'g'),('end',0,240,None,'end')]
TOT=sum(c[2] for c in CL); starts=np.cumsum([0]+[c[2] for c in CL])
def load(src,a,n):
    p=subprocess.run(['ffmpeg','-loglevel','error','-i',f'rec/mute{src}.mkv','-vf',f'trim=start_frame={a}:end_frame={a+n}','-fps_mode','passthrough','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
    v=np.frombuffer(p,np.uint8).reshape(-1,192,256,3); assert len(v)==n,(src,a,n,len(v)); return v
def text(f,s,y,k,x=None,col=((255,255,255),(150,235,255)),t=99):
    """pixel text with hard shadow; slides in over 8 frames"""
    w=len(s)*8*k; x=(W-w)//2 if x is None else x; x+=int(max(0,8-t)**2*9)
    m=np.zeros((8,len(s)*8),int)
    for i,c in enumerate(s): m[:,i*8:i*8+8]=FONT[ord(c)-32]
    M=up(m,k)
    for dx,dy,mode in((k,k,0),(k//2,k//2,0),(0,0,1)):
        x0,y0=x+dx,y+dy; cx0=max(0,-x0); cx1=min(M.shape[1],W-x0)
        if cx1<=cx0: continue
        mm=M[:min(M.shape[0],H-y0),cx0:cx1]; reg=f[y0:y0+mm.shape[0],x0+cx0:x0+cx1]
        if mode: reg[mm==3]=col[0]; reg[mm==2]=col[1]
        else: reg[mm>0]=(0,0,24)
def strip(f,y0,y1): 
    r=f[y0:y1]; r[:]=cv2.convertScaleAbs(r,alpha=.38).reshape(r.shape)
LOGO=art.logo(); WH=scenes.whale(176,88); BASE=art.parallax_base()
def paste(f,ix,P,k,x,y):
    M=up(ix,k); c=P[M]; x1=min(W,x+M.shape[1]); reg=f[y:y+M.shape[0],x:x1]; m=M[:,:x1-x]>0; reg[m]=c[:,:x1-x][m]
def stars(cam):
    rows=np.empty((135,240),int); xs=np.arange(240)
    for y in range(135):
        r=y%64; r=r if r<32 else 63-r; L=art.LAYERS[r]; sp={'N':.5,'M':.25,'F':.125}[L]; rows[y]=BASE[r][((xs+cam*sp+(y//32)*8).astype(int))%32]
    return up(ALIVE[rows],8)
def frame(ci,i,v,meta,cache):
    src,a,n,cap,lay=CL[ci]
    if lay=='end':
        f=stars(i*2.5).copy(); paste(f,WH,ALIVE,6,int(432+max(0,40-i)**1.6*3) ,330); paste(f,LOGO,LP,7,120,60)
        if i>20: text(f,"A HOMEBREW GAME",905,7,t=i-20)
        if i>32: text(f,"FOR THE MASTER SYSTEM",980,6,t=i-32)
        if i<8: cv2.addWeighted(f,1,np.full_like(f,255),1-i/8,0,f)
        if i>n-36: f=cv2.convertScaleAbs(f,alpha=max(0,(n-1-i)/36))
        return f
    g=v[i]
    if lay=='panel':
        f=np.zeros((H,W,3),np.uint8); f[:]=(0,0,28); f[50:1030,590:1890]=(85,170,255); f[56:1024,596:1884]=0
        f[60:1020,600:1880]=cv2.resize(g,(1280,960),interpolation=cv2.INTER_NEAREST)
        text(f,"TRUE",150,8,40,t=i); text(f,"PARALLAX",230,8,40,t=i-4)
        for j,s in enumerate(("THREE DEPTHS","OF STARS",'',"ONE HARDWARE","LAYER",'',"ANIMATED","TILES",'',"60 FRAMES","A SECOND")):
            if s and i>16+j*7: text(f,s,400+j*48,5,40,t=i-16-j*7)
        return f
    if lay in('story','logo'): y0=5
    else: y0=cache['y'][i]
    f=cv2.resize(g[y0:y0+135,8:248],(W,H),interpolation=cv2.INTER_NEAREST)
    if lay=='logo':
        paste(f,LOGO,LP,7,120,90)
        if i<10: cv2.addWeighted(f,1,np.full_like(f,255),1-i/10,0,f)
    if lay=='story':
        L=cap.split('|'); y=60
        for j,s in enumerate(L):
            if i>30+j*24: text(f,s,y+j*90,9,t=i-30-j*24)
        if ci==0 and i<30: f=cv2.convertScaleAbs(f,alpha=i/30)
    if lay in('g','g2','name') and cap and (cap!="FREE THEM" or i>=96):
        k=10 if len(cap)<19 else 9; y=930
        if lay=='name': strip(f,900,1040); text(f,cap,y,k,col=((255,255,255),(255,190,60)),t=i+2)
        else: strip(f,900,1040); text(f,cap,y,k,t=99 if lay=='g2' else i-(96 if cap=="FREE THEM" else 0))
    if lay in('g','name') and i<3 and lay=='name': cv2.addWeighted(f,1,np.full_like(f,255),.35-i*.12,0,f)
    return f
def prep(ci):
    src,a,n,cap,lay=CL[ci]
    if lay=='end': return None,None,{}
    v=load(src,a,n); m=[list(map(int,r)) for r in csv.reader(open(f'rec/mute{src}.csv'))][a:a+n]; ys=[]; y=None
    for r in m:   # follow the craft, clear of the caption strip
        t=min(57,max(16,r[4]-52)); y=t if y is None else y+(t-y)*.07; ys.append(int(round(y)))
    return v,m,{'y':ys}
def enc(path): return subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r','60','-i','-','-c:v','libx264','-preset','veryfast','-crf','17','-pix_fmt','yuv420p','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-vf','scale=out_color_matrix=bt709','-threads','1',path],stdin=subprocess.PIPE)
def audio():
    sr=48000; mix=np.zeros(int(TOT*sr/60)+sr); at=lambda fr:int(fr*sr/60)
    def synth(ev,n,name):
        open(f'/tmp/{name}.ev','w').write(''.join(f"{a} {b:02X}\n" for a,b in ev)); subprocess.run(['/tmp/psg',f'/tmp/{name}.ev',str(n),f'/tmp/{name}.raw'],check=True); return np.fromfile(f'/tmp/{name}.raw',np.int16)/32768
    def tune(b,n):
        ev=[];fr=0;i=1 if b[0]==1 else 0;s=i
        while fr<n:
            c=b[i]; i+=1
            if c==0:
                if s==0: break
                i=s
            elif 0x38<=c<0x40: fr+=c-0x37
            else: ev.append((fr,c))
        return ev
    T=music.tunes(); S=music.story_tunes(); gate=starts[-2]+87-0
    def put(x,fr,g,fo=0):
        x=x.copy()*g; k=240; x[:k]*=np.linspace(0,1,k); 
        if fo: x[-fo:]*=np.linspace(1,0,fo)
        mix[at(fr):at(fr)+len(x)]+=x[:len(mix)-at(fr)]
    put(synth(tune(S['MUS_STORY'],576),576,'st'),0,.8,9000); g0=starts[2]
    put(synth(tune(T['MUS_GAME'],gate-g0),gate-g0,'gm'),g0,.8,400); put(synth(tune(T['MUS_CLEAR'],200),200,'cl'),gate,.85)
    for ci,(src,a,n,cap,lay) in enumerate(CL):
        if lay=='end': continue
        m=[int(r.split(',')[0]) for r in open(f'rec/mute{src}.csv')]; f0=m[0]
        ev=[(int(x.split()[0])-f0,int(x.split()[1],16)) for x in open(f'rec/mute{src}.psg')]; ev=[(max(0,e),b) for e,b in ev]
        x=synth(ev,a+n+2,'fx'); put(x[at(a):at(a+n)],starts[ci],.75,480)
    pk=np.abs(mix).max(); mix*=.89/pk; mix=mix[:at(TOT)]; mix[-9600:]*=np.linspace(1,0,9600)
    print('peak before gain',round(pk,2),'rms',round(float(np.sqrt((mix**2).mean())),3)); st=(np.stack([mix,mix],1)*32767).astype(np.int16); st.tofile('/tmp/mix.raw')
    subprocess.run(['ffmpeg','-loglevel','error','-y','-f','s16le','-ar','48000','-ac','2','-i','/tmp/mix.raw','rec/trailer.wav'],check=True)
if __name__=='__main__':
    mode=sys.argv[1]; print('frames',TOT,TOT/60,'s')
    if mode=='audio': audio()
    elif mode=='stills':
        out=[]
        for ci,c in enumerate(CL):
            v,m,k=prep(ci)
            for i in ([c[2]*2//3] if c[4]!='end' else [60,150]): out.append(cv2.resize(frame(ci,i,v,m,k),(640,360),interpolation=cv2.INTER_AREA)); 
        while len(out)%4: out.append(np.zeros_like(out[0]))
        cv2.imwrite('rec/stills.png',np.vstack([np.hstack(out[i:i+4]) for i in range(0,len(out),4)])[:,:,::-1])
    else:
        half=[i for i in range(len(CL)) if (starts[i]<TOT*.47)==(mode=='a')]; p=enc(f'rec/part_{mode}.tmp.mp4')
        for ci in half:
            v,m,k=prep(ci)
            for i in range(CL[ci][2]): p.stdin.write(frame(ci,i,v,m,k).tobytes())
        p.stdin.close(); assert p.wait()==0; os.replace(f'rec/part_{mode}.tmp.mp4',f'rec/part_{mode}.mp4')
