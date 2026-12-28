"""Sound effects synthesised from scratch (13.3 kHz, 8-bit) and a vocoded cockpit computer voice (espeak-ng)."""
import numpy as np,wave,subprocess,os,tempfile
R=22050;rs=np.random.RandomState(7);OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../res/sfx');os.makedirs(OUT,exist_ok=True)
T=lambda d:np.arange(int(d*R))/R
E=lambda t,d:np.exp(-t/d)
def filt(x,lo,hi,o=4):
    X=np.fft.rfft(x);f=np.maximum(np.fft.rfftfreq(len(x),1/R),1);return np.fft.irfft(X/(1+(lo/f)**o)/(1+(f/hi)**o),len(x))
nz=lambda t:rs.normal(size=len(t))
def osc(f,shape='s'):
    p=np.cumsum(np.broadcast_to(f,np.shape(f)))/R%1;return np.sin(2*np.pi*p) if shape=='s' else np.where(p<.5,1.,-1.) if shape=='q' else 2*p-1
def at(x,y,s):
    k=int(s*R);o=np.zeros(max(len(x),k+len(y)));o[:len(x)]=x;o[k:k+len(y)]+=y;return o
def movlp(x,fc):         # one-pole low-pass with a moving cutoff
    y=0.;o=np.empty(len(x));a=1-np.exp(-2*np.pi*np.asarray(fc)/R)
    for i in range(len(x)): y+=a[i]*(x[i]-y);o[i]=y
    return o
tot=0
def save(n,x,drive=1.0,peak=.97):
    global tot
    x=np.tanh(drive*x/np.abs(x).max());x=x/np.abs(x).max()*peak;k=min(len(x),160);x[-k:]*=np.linspace(1,0,k)
    w=wave.open(f'{OUT}/{n}.wav','wb');w.setparams((1,2,R,0,'NONE',''));w.writeframes((x*32000).astype('<i2').tobytes());w.close();tot+=len(x);print('%-9s %.2fs rms %.2f'%(n,len(x)/R,np.sqrt((x**2).mean())))
def boom(d,body,dk,sub=1.0,crack=.5,seed=1):
    t=T(d);n=movlp(nz(t),180+body*E(t,dk*.45));n/=np.abs(n).max();s=osc(38+75*E(t,.09))*E(t,dk*.8);c=filt(nz(t),1500,6000)*E(t,.018)
    r=np.interp(t,np.arange(0,d+.05,.03),rs.uniform(.55,1.,len(np.arange(0,d+.05,.03))));return n*r*E(t,dk)*1.5+sub*s+crack*c/2.5
if __name__=='__main__':
    t=T(.24);save('fire',osc(260+2300*E(t,.045),'w')*E(t,.075)*.8+osc(130+1150*E(t,.05),'q')*E(t,.06)*.5+filt(nz(t),1200,6000)*E(t,.012)*.5+osc(55+120*E(t,.03))*E(t,.06),1.7)
    t=T(.30);x=osc(220+2900*E(t,.05),'w')*E(t,.085)+osc(224+2700*E(t,.052),'w')*E(t,.085)+filt(nz(t),900,5000)*E(t,.02)*.7+1.2*osc(50+140*E(t,.035))*E(t,.08);save('fire2',x,1.9)
    t=T(.34);save('efire',osc(900*E(t,.16)+150+90*np.sin(2*np.pi*34*t),'q')*E(t,.12)*.7+osc(450*E(t,.16)+75)*E(t,.14),1.2,.8)
    save('boom',boom(.95,4200,.26),2.6)
    x=boom(1.9,5200,.55,1.2,.7);
    for s in(.17,.36,.6): x=at(x,.75*boom(1.0,3500,.25,.8),s)[:int(1.9*R)]
    save('bigboom',x,2.8)
    t=T(.5);save('hit',movlp(nz(t),300+5200*E(t,.05))*E(t,.12)*3+osc(48+170*E(t,.06),'w')*E(t,.16)+.45*osc(1870.)*0+.5*osc(np.full(len(t),743.))*E(t,.09)*osc(np.full(len(t),1181.)),2.4)
    t=T(.32);save('ping',(osc(np.full(len(t),1320.))+.4*osc(np.full(len(t),2640.)))*E(t,.09)*(1+.0*t)+at(np.zeros(1),(osc(np.full(len(t)-1600,1320.)))*E(t[:-1600],.07)*.35,1600/R)[:len(t)],1.0,.7)
    x=np.zeros(1)
    for i,f in enumerate((523,659,784,1047,1319,1568)): u=T(.22);x=at(x,(osc(np.full(len(u),f*1.),'q')*.35+osc(np.full(len(u),f*1.))+.4*osc(np.full(len(u),f*2.01)))*E(u,.085),i*.055)
    save('pickup',x,1.2,.85)
    t=T(.2);save('ricochet',osc(2600+1500*E(t,.03)-1200*t/.2)*E(t,.06)+filt(nz(t),2500,6400)*E(t,.018),1.3,.75)
    t=T(.85);save('missile',movlp(nz(t),500+4200*np.clip(t/.18,0,1)*E(np.maximum(t-.18,0),.3))*np.clip(t/.03,0,1)*E(t,.33)*2.2+osc(90+260*np.clip(t/.4,0,1),'w')*E(t,.25)*.45,2.0)
    t=T(.11);save('lock',osc(np.full(len(t),1760.),'q')*.5*np.where((t%.055)<.035,1,0),1.0,.55)
    t=T(.5);save('alarm',osc(np.where(t<.25,740.,988.),'q')*.5+osc(np.where(t<.25,370.,494.))*.5,1.0,.6)
    t=T(.09);save('select',osc(np.where(t<.04,880.,1320.),'q')*E(t,.06),1.0,.6)
    t=T(1.0);save('launch',osc(80+900*(t/1.0)**2,'w')*np.clip(t/.1,0,1)*E(np.maximum(t-.7,0),.1)*.6+movlp(nz(t),300+5000*t**2)*np.clip(t/.3,0,1)*E(np.maximum(t-.7,0),.12)*1.5,1.8)
    t=T(1.15);m=1+.6*osc(np.full(len(t),23.));f=np.interp(t,[0,.25,.6,1.15],[95,150,120,52]);save('roar',(osc(f,'w')+osc(f*1.51,'w')*.7+osc(f*.5,'q')*.7)*m*np.clip(t/.05,0,1)*E(np.maximum(t-.7,0),.18)+movlp(nz(t),np.full(len(t),900.))*.8*E(np.maximum(t-.6,0),.2),2.2)
    # voice: envelope of the speech drives a buzzing carrier (24-band vocoder) + a little dry signal
    def voice(n,txt,p=38,sp=150):
        f=tempfile.mktemp('.wav');subprocess.check_call(['espeak-ng','-v','en-us+f3','-p',str(p),'-s',str(sp),'-a','190','-w',f,txt]);w=wave.open(f);sr=w.getframerate();x=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(float);w.close();os.remove(f)
        X=np.fft.rfft(x);X[np.fft.rfftfreq(len(x),1/sr)>6300]=0;x=np.fft.irfft(X,len(x));x=np.interp(np.arange(0,len(x)/sr,1/R),np.arange(len(x))/sr,x);k=np.where(np.abs(x)>300)[0];x=x[max(0,k[0]-100):k[-1]+400];x/=np.abs(x).max()
        t=np.arange(len(x))/R;car=osc(np.full(len(t),117.),'w')+osc(np.full(len(t),117.9),'w')*.7+osc(np.full(len(t),175.5),'w')*.5+.25*rs.normal(size=len(t));y=np.zeros(len(x));ed=np.geomspace(140,6300,25)
        for a,b in zip(ed,ed[1:]):
            q=np.abs(filt(x,a,b,8));ker=np.exp(-np.linspace(-2,2,2*90+1)**2);q=np.convolve(q,ker/ker.sum(),'same');c=filt(car,a,b,8);y+=q*c/np.sqrt((c**2).mean())
        y/=np.abs(y).max();z=.75*y+.55*x;d=int(.021*R);z=at(z,.28*z,.021)[:len(z)+d];save('v_'+n,z,2.6)
    if 0: voice('ready','Get ready');voice('clear','Sector clear');voice('warning','Warning!',46,145);voice('shield','Shield low');voice('over','Game over',30,130);voice('win','Mission complete',36,140);voice('missile','Missiles armed',40,155)
    print('total KB',tot//1024)
