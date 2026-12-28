import sys,os,re;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import numpy as np;from rom import run
core='/home/claude/dl/picodrive/picodrive_libretro.so'
def vals(o,k):return [int(x) for x in re.findall(r'(?:^|\n)%s = (-?\d+)'%re.escape(k),o)]
def ok(n,c,x=''):print('PASS' if c else 'FAIL',n,x)
menu="run 60\npress start 4\nrun 12\npress down 4\nrun 12\npress start 4\nrun 12\npress start 4\nrun 12\n"
go=menu+"press start 4\nuntil $scene 4 60\n"
c,o=run(core,go+"until $t 116 400\npeek $px\nhold right\nrun 24\nrelease right\npeek $px\nhold left\nrun 40\nrelease left\npeek $px\npeek $charge\npress a 6\nrun 6\npeek $charge\nhold b\nrun 60\nshot p1\nrelease b\npeek $charge\npeek $spd\npress start 6\nrun 10\npeek $paused\npeek $t\nrun 30\npeek $t\nshot p2\npress start 6\nrun 20\npeek $paused\nrun 900\npeek $hits\npeek $pos\nshot p3\n")
px=vals(o,'px');ch=vals(o,'charge');t=vals(o,'t');p=vals(o,'paused')
ok('steering',px[1]>px[0] and px[2]<px[1],px);ok('fire and surge use charge',ch[1]<ch[0] and ch[2]<ch[1]-10,ch);ok('pause/resume',p==[1,0] and t[0]==t[1],(p,t));ok('hands-off craft hits scenery',vals(o,'hits')[0]>0,(vals(o,'hits'),vals(o,'pos')))
s="run 60\npress start 4\nrun 12\npress start 4\nrun 12\npress start 4\nrun 12\npress start 4\nrun 12\n"
for r in range(3):s+=f"peek $track\npress start 4\nuntil $scene 4 60\npoke $demo 2\nuntil $scene 5 8000\nrun 30\nshot c{r}a\npoke $demo 0\npress start 4\nuntil $scene 6 60\nrun 30\nshot c{r}b\npress start 6\nrun 30\n"
s+="peek $scene\npeek $unlock\nshot un\npress start 6\nrun 30\npeek $scene\n"+''.join('peek $cup+%d\n'%(i*4) for i in range(6))+"run 1400\npeek $demo\nshot at\npress start 6\nrun 20\npeek $scene\n"
c,o=run(core,s);ok('full cup, unlock screen, back to title',c==0 and vals(o,'track')==[0,1,2] and vals(o,'scene')[:2]==[8,0] and vals(o,'unlock')==[9],(c,vals(o,'track'),vals(o,'scene')));ok('attract mode starts and exits',vals(o,'demo')==[1] and vals(o,'scene')[2]==0)
# audio: lead melody of the title, then a menu blip and the engine through PWM
c,o=run(core,"run 70\naudio t\nrun 300\naudio off\npress start 4\nrun 4\naudio m\npress down 4\nrun 20\naudio off\n");
def load(n):return np.fromfile('tests/out/%s.raw'%n,np.int16).reshape(-1,2).astype(float)
a=load('t');R=len(a)/300*60;m=a.mean(1);F=np.abs(np.fft.rfft(m*np.hanning(len(m))));f=np.fft.rfftfreq(len(m),1/R)
pk=[];G=F.copy();G[f<200]=0
for _ in range(12):
    j=G.argmax();pk.append(69+12*np.log2(f[j]/440));G[max(0,j-60):j+60]=0
c=[abs(x-round(x))*100 for x in pk];scale={2,4,5,7,9,10,0,1}
ok('music in tune and in key',np.median(c)<12 and sum(round(x)%12 in scale for x in pk)>=11,'notes %s, median %.0f cents off'%([int(round(x)) for x in pk],np.median(c)))
ok('no clipping, both speakers',abs(a).max()<32000 and a.std(0).min()>300,(abs(a).max(),a.std(0).round()))
b=load('m').mean(1);run(core,"run 70\nrun 300\npress start 4\nrun 4\naudio m\nrun 24\naudio off\n");q=load('m').mean(1);n=min(len(b),len(q));d=b[:n]-q[:n];x=np.abs(np.fft.rfft(d*np.hanning(n)));fr=np.fft.rfftfreq(n,1/R);k=fr>400;pkf=fr[k][x[k].argmax()]
ok('menu blip through PWM (difference from a silent run)',abs(pkf-1320)<25,'%.0f Hz, rms %.0f'%(pkf,d.std()))
c,o=run(core,go+"run 90\naudio e\nrun 9\naudio off\n");a=load('e');x=a[2::4,0];d=np.abs(np.diff(x));ok('engine hum, no clicks',a.std()>200 and d.max()<14*d.mean(),(a.std().round(),(d.max()/d.mean()).round(1)))
c,o=run(core,go+"run 200\nreset\nrun 120\npeek $scene\nshot rs\npress start 6\nrun 12\npeek $scene\n");ok('RESET button returns to a working title',c==0 and vals(o,'scene')==[0,1],vals(o,'scene'))
c,o=run(core,"run 40\npoke $mode 1\npoke $track 2\npoke $scene 3\nrun 4\npress start 6\nuntil $scene 4 90\npoke $demo 2\nuntil $scene 5 8000\nrun 60\nsavewrite vg.srm\nrun 30\npeek $best+8\n");w=re.findall(r'= (\d+)',o)[-1];c,o2=run(core,"saveload vg.srm\nrun 60\npeek $best+8\n");r=re.findall(r'= (\d+)',o2)[-1]
ok('best lap survives power-off',w==r and int(w)>300,(w,r))
for t in range(6):
    c,o=run(core,f"run 40\npoke $mode 1\npoke $track {t}\npoke $scene 3\nrun 4\npress start 6\nuntil $scene 4 90\npoke $demo 2\nuntil $t 130 900\npeek @stat_frames\nuntil $t 2000 5000\npeek @stat_frames\n");f=vals(o,'frames');n=int(re.findall(r'after (\d+) frames',o)[-1]);print('track',t+1,'%.1f fps in PicoDrive over %d s'%((f[1]-f[0])*60/n,n/60))
