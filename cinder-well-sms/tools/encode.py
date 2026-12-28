"""Quantise every set to its own 16-colour palette, then encode all clips as tear-free tile deltas.
Output: build/tiles.bin (planar tiles), build/streams.bin (16K banks), src/video_data.[ch]"""
import sys,os,subprocess,numpy as np
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0,'tools');from config import *
from PIL import Image,ImageDraw,ImageFont
CW,CH,NC=32,14,448
SLOT0=105;  # 0-95 UI, 96-104 companion sprite
NS=448-SLOT0
TILE_BANK=int(os.environ.get('TILE_BANK','8'));STREAM_BANK=8
QUAL=float(os.environ.get('QUAL','1'))
TH_KEEP,TH_DICT=70*QUAL,85*QUAL
QSCENE=float(os.environ.get('QSCENE','3'))  # stricter for places you linger in, looser for combat motion
CAPS={'walk':168,'stai':168,'jun0':205,'jun1':205,'jun2':205,'titl':225}
rng=np.random.default_rng(1)
ALL=np.array([[(c>>(2*k)&3)*85. for k in range(3)] for c in range(64)])
WT=np.array([.9,1.25,.75])
pi,pj=np.triu_indices(64)
def pick_palette(px):
    """greedy + swap choice of 16 of the 64 SMS colours under pair dithering"""
    a,b=ALL[pi],ALL[pj];d=b-a;dd=(d**2).sum(1)
    E=np.zeros((len(pi),len(px)),np.float32)
    for k in range(len(pi)):
        r=np.clip(((px-a[k])@d[k])/dd[k],0,1) if dd[k] else np.zeros(len(px))
        E[k]=(((a[k]+r[:,None]*d[k]-px)**2)*WT).sum(1)+(.10*dd[k]+.13*((d[k]-d[k].mean())**2).sum())*r*(1-r)
    idx=np.zeros((64,64),int);idx[pi,pj]=idx[pj,pi]=np.arange(len(pi))
    def cost(S):S=np.array(S);return E[idx[np.ix_(S,S)][np.triu_indices(len(S))]].min(0)
    S=[0];cur=E[idx[0,0]].copy()
    while len(S)<16:
        best=min((np.minimum(cur,E[idx[c,S+[c]]].min(0)).sum(),c) for c in range(64) if c not in S)
        c=best[1];cur=np.minimum(cur,E[idx[c,S+[c]]].min(0));S.append(c)
    for _ in range(2):
        for i in range(1,16):
            rest=S[:i]+S[i+1:];cur=cost(rest)
            S[i]=min((np.minimum(cur,E[idx[c,rest+[c]]].min(0)).sum(),c) for c in range(64) if c not in rest)[1]
    return [0]+sorted(S[1:],key=lambda c:ALL[c]@[.3,.59,.11])
FONT='/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf'
def logo(fr):
    im=Image.fromarray(fr);dr=ImageDraw.Draw(im)
    f=ImageFont.truetype(FONT,30);txt='CINDERWELL';w=dr.textlength(txt,font=f);x=(256-w)/2;y=70
    m=Image.new('L',(256,112),0);ImageDraw.Draw(m).text((x,y),txt,font=f,fill=255);M=np.array(m)>110
    from scipy.ndimage import binary_dilation as D
    a=np.array(im);o=D(M,iterations=2);a[o]=0
    ys=np.arange(112)[:,None];g=np.clip((ys-76)/24.,0,1)[...,None]
    col=(1-g)*np.array([255,255,170])+g*np.array([255,85,0]);a[M]=np.broadcast_to(col[:, :],(112,256,3)).astype(np.uint8)[M] if col.shape[1]==1 else a[M]
    return a
def load(s,c):
    if (s,c) in ART:                     # your own pictures: any size, cut to 256x112
        from PIL import ImageOps
        return np.stack([np.array(ImageOps.fit(Image.open(f).convert('RGB'),(256,112),Image.LANCZOS)) for f in ART[s,c]])
    return np.fromfile(f'build/frames/{s}_{c}.raw',np.uint8).reshape(-1,112,256,3)
def fresh(s):
    """prepares a set only if its pictures changed; the source zip carries the prepared frames, not the 300 MB they came from"""
    P=lambda x:f'build/frames/{s}{x}';E=os.path.exists;mine=[c for c in SETS[s] if (s,c) in ART];cl=list(SETS[s])
    def back(a):
        if E(a+'0'):os.replace(a+'0',a)
    if not mine:
        back(P('.pal'));[back(P(f'_{c}.idx')) for c in cl]
        if E(P('.pal')) and all(E(P(f'_{c}.idx')) for c in cl) and not any(E(P(f'_{c}.raw')) and os.path.getmtime(P(f'_{c}.raw'))>os.path.getmtime(P('.pal')) for c in cl):return
        if not all(E(P(f'_{c}.raw')) for c in cl):raise SystemExit(f'the footage of "{s}" is missing: run make footage')
        return prep(s)
    for a in [P('.pal')]+[P(f'_{c}.idx') for c in mine]:
        if E(a) and not E(a+'0'):os.replace(a,a+'0')
    whole=len(mine)==len(cl) or all(E(P(f'_{c}.raw')) for c in cl if c not in mine)
    if whole:prep(s)
    else:prep(s,mine,list(open(P('.pal0'),'rb').read()))   # the rest of the set keeps its 16 colours, so these must use them
    print(f'{s}: {len(mine)} of your animations'+('' if whole else ', in the colours of the original picture'),flush=True)
def prep(s,only=None,pal=None):
    cl={c:v for c,v in SETS[s].items() if not only or c in only};fr={}
    for c,v in cl.items():
        a=load(s,c)[:v[1]]
        if s=='title' and (s,c) not in ART:a=np.stack([logo(x) for x in a]);
        fr[c]=a
        a.tofile(f'build/frames/{s}_{c}.in')
    px=np.concatenate([a[::max(1,len(a)//4)].reshape(-1,3) for a in fr.values()]).astype(np.float32)
    u=px[rng.integers(0,len(px),1800)];q=(px//24).astype(int);_,first,cnt=np.unique(q@[1,16,256],return_index=True,return_counts=True)
    ok=first[cnt>len(px)*.0003];v=px[ok[np.random.default_rng(2).integers(0,len(ok),900)]]
    pal=pal or pick_palette(np.concatenate([u,v]))
    open(f'build/frames/{s}.pal','wb').write(bytes(pal))
    args=['build/dither',f'build/frames/{s}.pal']
    for c in cl:args+=[f'build/frames/{s}_{c}.in',f'build/frames/{s}_{c}.idx']
    subprocess.check_call(args);return pal
# ---------------------------------------------------------------- encoder
tiles={};tilelist=[]
def tid(b):
    if b not in tiles:tiles[b]=len(tilelist);tilelist.append(b)
    return tiles[b]
def cells(fr):return fr.reshape(CH,8,CW,8).transpose(0,2,1,3).reshape(NC,64)
class Enc:
    def __init__(s,pal,cap):
        s.rgb=ALL[pal].astype(np.float32);s.cap=cap;s.ids=[];s.F=np.zeros((0,49),np.float32);s.pos={}
        s.reset()
    def reset(s):s.vram=-np.ones(NS,int);s.cell=-np.ones(NC,int);s.age=np.zeros(NS,int);s.t=0;s.prot=np.zeros(NS,bool)
    def feat(s,t):
        x=(s.rgb[t]*np.sqrt(WT).astype(np.float32)).reshape(-1,4,2,4,2,3).mean((2,4)).reshape(len(t),48)
        det=s.rgb[t].std(1).mean(1,keepdims=True)*2
        det=np.concatenate([det[:,:1]],1)
        return np.concatenate([x,det],1)
    def reg(s,i,f):
        if i not in s.pos:s.pos[i]=len(s.ids);s.ids.append(i);s.F=np.concatenate([s.F,f[None]])
    def D(s,a,b):return np.maximum((a**2).sum(1)[:,None]+(b**2).sum(1)-2*a@b.T,0)/48
    def step(s,fr,maxup):
        """one displayed frame -> [(uploads{slot:id}, cellchanges{cell:slot})]"""
        T=cells(fr);u,inv=np.unique(T,axis=0,return_inverse=True);inv=inv.ravel();F=s.feat(u);cur=s.cell
        want=-np.ones(NC,int) # id wanted per cell
        # keep cells that are close enough
        keep=np.zeros(NC,bool)
        if cur[0]>=0:
            cf=s.F[[s.pos[i] for i in s.vram[cur]]];e=((F[inv]-cf)**2).sum(1)/48;keep=e<TH_KEEP
        need=np.unique(inv[~keep]);assign={}
        if len(need):
            vs=np.array([k for k in range(NS) if s.vram[k]>=0],int);vid=s.vram[vs]
            G=np.array([(inv[~keep]==n).sum() for n in need],np.float32)
            if len(vs):
                Dv=s.D(F[need],s.F[[s.pos[i] for i in vid]]);bv=Dv.argmin(1);best=Dv.min(1);src=vid[bv].copy()
            else:best=np.full(len(need),1e9);src=-np.ones(len(need),int)
            # candidate ids for each need: near-duplicate already in dictionary, else itself
            cand=[];cf=[]
            if len(s.ids):Dd=s.D(F[need],s.F);bd=Dd.argmin(1);md=Dd.min(1)
            for k,n in enumerate(need):
                b=u[n].astype(np.uint8).tobytes()
                if b in tiles and tiles[b] in s.pos:cand.append(tiles[b]);cf.append(s.F[s.pos[tiles[b]]])
                elif len(s.ids) and md[k]<TH_DICT:cand.append(s.ids[bd[k]]);cf.append(s.F[bd[k]])
                else:cand.append(b);cf.append(F[n])
            cf=np.array(cf);Dc=s.D(F[need],cf)
            disp=set(cur[cur>=0]);keptslots=set(cur[keep]) if keep.any() else set()
            free=NS-len(disp);B=min(free,maxup)
            room=(s.cap-s.taper)-len(keptslots)
            best0,src0=best.copy(),src.copy()
            slotof={i:k for k,i in enumerate(s.vram) if i>=0}
            while True:
                best,src,chosen=best0.copy(),src0.copy(),[]
                while len(chosen)<min(B,room):
                    gain=np.maximum(best[None,:]-Dc.T,0)*G; g=gain.sum(1)
                    if chosen:g[chosen]=-1
                    k=int(g.argmax())
                    if g[k]<=0 or (best<TH_KEEP).all():break
                    chosen.append(k);bt=Dc[:,k]<best;best=np.where(bt,Dc[:,k],best);src=np.where(bt,-2-k,src)
                used=[k for k in chosen if (src==-2-k).any()]
                newn=len({cand[k] for k in used if cand[k] not in slotof})
                reuse={slotof[i] for i in [int(x) for x in src if x>=0]+[cand[k] for k in used if cand[k] in slotof]}-disp
                short=newn+len(reuse)-(NS-len(disp))
                if short<=0:break
                B=min(B,len(chosen))-short
                if B<=0:  # nothing new fits: only displayed tiles may be reused
                    ds=[slotof[int(i)] for i in s.vram[sorted(disp)]];di=s.vram[ds]
                    src=di[s.D(F[need],s.F[[s.pos[i] for i in di]]).argmin(1)];used=[];break
            res={}
            for k in used:
                c=cand[k]
                if isinstance(c,bytes):c=tid(c);s.reg(c,cf[k])
                res[k]=c
            for k,n in enumerate(need):assign[n]=res[-2-src[k]] if src[k]<=-2 else int(src[k])
        up={};ch={};s.t+=1;s.before=set(cur)
        where={i:k for k,i in enumerate(s.vram) if i>=0}
        ids=set(assign.values());dispslots=set(cur[cur>=0]);usedreuse={where[i] for i in ids if i in where}
        fr_=[k for k in range(NS) if k not in dispslots and k not in usedreuse]
        fr_.sort(key=lambda k:(s.vram[k]>=0 and s.prot[k],s.age[k]))
        for i in sorted(ids):
            if i not in where:
                if not fr_:return s.fail()
                k=fr_.pop(0);where[i]=k;up[k]=i;s.vram[k]=i;s.prot[k]=False
        for c in range(NC):
            if not keep[c]:
                k=where[assign[inv[c]]]
                if k!=cur[c]:ch[c]=k
        for c,k in ch.items():s.cell[c]=k
        s.age[np.unique(s.cell)]=s.t
        s.err+=float(((F[inv]-s.F[[s.pos[i] for i in s.vram[s.cell]]])**2).sum()/48/NC);s.nf+=1;s.maxd=max(s.maxd,len(np.unique(s.cell)))
        return up,ch
    taper=0;err=0.;nf=0;maxd=0;parks=0;phases=0
    def fail(s):raise Exception('no slot')
    def settle(s,st,img):
        """show the target picture at once (in whatever slots are free), then move tiles home unseen"""
        a=[]
        if (s.cell!=st[1]).any():
            u,c=s.step(img,102)
            if u or c:a=[(u,c)]
        return a+s.converge(st)
    def preload(s,st,limit):
        """upload tiles of the target layout whose own slots are off screen right now"""
        tv,tc=st;disp=set(s.cell)|s.before;up={}
        for k in np.unique(tc):
            if len(up)>=limit:break
            if s.vram[k]!=tv[k] and k not in disp:up[k]=tv[k];s.vram[k]=tv[k];s.prot[k]=True
        return up
    def save(s):return s.vram.copy(),s.cell.copy()
    def restore(s,st):s.vram,s.cell=st[0].copy(),st[1].copy()
    def converge(s,st):
        """reach the exact slot layout st from here"""
        tv,tc=st;recs=[]
        while (s.cell!=tc).any() or (s.vram[tc]!=tv[tc]).any():
            need=np.unique(tc);todo=np.where(s.cell!=tc)[0];disp=set(s.cell)
            up={k:tv[k] for k in need if s.vram[k]!=tv[k] and k not in disp}
            for k,i in up.items():s.vram[k]=i
            ch={c:tc[c] for c in todo if s.vram[tc[c]]==tv[tc[c]]}
            if not up and not ch:
                # slot cycles: show the *target* tile from a spare slot for a moment, which frees the blocked slot
                nd=set(need)|disp;spare=[k for k in range(NS) if k not in nd];tmp={}
                blocked=[k for k in need if s.vram[k]!=tv[k] and k in disp]
                for k in blocked:
                    cs=np.where(s.cell==k)[0];ids={tv[tc[c]] for c in cs}-set(tmp)
                    if len(ids)>len(spare):continue
                    for i in ids:tmp[i]=spare.pop();up[tmp[i]]=i;s.vram[tmp[i]]=i
                    for c in cs:ch[c]=tmp[tv[tc[c]]]
                if not ch: # no spare slot: borrow the nearest correct tile for one phase
                    good=[g for g in need if s.vram[g]==tv[g]] or [g for g in disp if g!=blocked[0]]
                    gf=s.F[[s.pos[s.vram[g]] for g in good]]
                    for k in blocked[:max(1,len(blocked)//3)]:
                        for c in np.where(s.cell==k)[0]:
                            d=((gf-s.F[s.pos[tv[tc[c]]]])**2).sum(1);ch[c]=good[int(d.argmin())]
                    s.parks+=1
            for c,k in ch.items():s.cell[c]=k
            recs.append((up,ch))
            assert len(recs)<150
        # hub tiles that are merely stale must also be restored so the loop is exact
        up={k:tv[k] for k in range(NS) if tv[k]>=0 and s.vram[k]!=tv[k] and k in set(tc)}
        assert not up
        s.phases=max(s.phases,len(recs))
        return recs
def pack(up,ch,hold,ev):
    o=bytearray([hold,ev]);items=sorted((i,k) for k,i in up.items());j=0
    while j<len(items):
        i0,k0=items[j];hi=(k0+SLOT0)>>8;n=1
        while j+n<len(items) and items[j+n][0]==i0+n and (items[j+n][1]+SLOT0)>>8==hi and n<127 and (i0+n)&511:n+=1
        o+=bytes([n|hi<<7,(i0>>9)+0,((i0&511)<<5)&255,0x80|((i0&511)<<5)>>8])+bytes((items[j+x][1]+SLOT0)&255 for x in range(n));j+=n
    o.append(0)
    cs=sorted(ch.items());p=0;j=0
    while j<len(cs):
        c,k=cs[j];sk=c-p
        while sk>254:o+=bytes([254,0]);sk-=254
        hi=(k+SLOT0)>>8;n=1
        while j+n<len(cs) and cs[j+n][0]==c+n and (cs[j+n][1]+SLOT0)>>8==hi and n<127:n+=1
        o+=bytes([sk,n|hi<<7])+bytes((cs[j+x][1]+SLOT0)&255 for x in range(n));p=c+n;j+=n
    o.append(255);return bytes(o)
stream=bytearray()
def emit(rec):
    pos=len(stream)&16383
    if pos+len(rec)+1>16384:
        stream.append(0xFF);stream.extend(b'\0'*((-len(stream))&16383))
    p=len(stream);stream.extend(rec);return p
def emit_clip(recs):
    if not recs:recs=[pack({},{},1,0)]
    p=[emit(r) for r in recs];return p[0],len(recs)
def main():
    os.makedirs('src',exist_ok=True);names=list(SETS)
    if '--nopal' not in sys.argv:
        with ThreadPoolExecutor(2) as ex:list(ex.map(fresh,names))
    clips=[];setrows=[];rep=[]
    def addclip(name,recs):
        a,n=emit_clip(recs);clips.append((name,a,n));return len(clips)-1
    index={}
    global TH_KEEP,TH_DICT
    for s in names:
        q=QUAL if s in ENEMIES or s.startswith(('walk','stairs','blades','cage')) else QSCENE;TH_KEEP,TH_DICT=70*q,85*q
        cl=SETS[s];pal=list(open(f'build/frames/{s}.pal','rb').read());n0=len(tilelist);b0=len(stream)
        e=Enc(pal,CAPS.get(s[:4],222));fr={c:np.fromfile(f'build/frames/{s}_{c}.idx',np.uint8).reshape(-1,112,256) for c in cl}
        hubs={}
        def snap(img):
            e.reset();u,c=e.step(img,999);return u,c
        mainc='idle' if 'idle' in cl else list(cl)[0]
        loops=[c for c in cl if cl[c][3]=='loop']
        hubnames=loops if s.startswith('jun') else [mainc]
        for h in hubnames:
            u,c=snap(fr[h][0]);hubs[h]=e.save();index[s,h,'snap']=addclip(f'{s}_{h}_snap',[pack(u,c,1,0)])
        def prot(h):e.prot[:]=False;e.prot[np.unique(hubs[h][1])]=True
        order=sorted(cl,key=lambda c:(c not in hubnames,))
        for c in order:
            rn,n,hold,kind,ev=cl[c];recs=[];mu=min(170,hold*40)
            if kind=='entry':
                u,ch=snap(fr[c][0]);index[s,c,'snap']=addclip(f'{s}_{c}_snap',[pack(u,ch,1,0)]);rng_=range(1,n);h=mainc
            elif c in hubnames:e.restore(hubs[c]);rng_=range(1,n);h=c
            else:e.restore(hubs[mainc]);rng_=range(0,n);h=mainc
            prot(h);exits=[]
            hubs_t=hubnames if s.startswith('jun') else [h]
            isidle=c in hubnames and kind=='loop' and not s.startswith(('walk','stairs','relic','title','victory','dawn'))
            if isidle:
                x={}
                for t in hubs_t:
                    if t==h:x[t]=-1;continue
                    e.restore(hubs[c]);x[t]=addclip(f'{s}_{c}_x0_{t}',[pack(a,b,1,0) for a,b in e.settle(hubs[t],fr[t][0])])
                exits.append(x);e.restore(hubs[c]);prot(h)
            if kind in('loop','entry'): # frame 0 already on screen: a hold-only record
                recs.append(pack({},{},hold,ev.get(0,0)))
            for f in rng_:
                left=n-1-f;ends=kind in('back','entry')
                e.taper=(0,55,40,25)[left+1] if ends and left<3 else ((45 if s.startswith('jun') else 20) if isidle and (s in ENEMIES or s.startswith('jun')) else 0)
                u,ch=e.step(fr[c][f],mu)
                if ends and left<3:u.update(e.preload(hubs[h],max(0,min(190,hold*44)-len(u))))
                e.taper=0
                recs.append(pack(u,ch,hold,ev.get(f,0)))
                if isidle:
                    st=e.save();ag=e.age.copy();pr=e.prot.copy();x={}
                    for t in hubs_t:x[t]=[pack(a,b,1,0) for a,b in (e.converge(hubs[t]) if t==c else e.settle(hubs[t],fr[t][0]))];e.restore(st)
                    exits.append(x);e.age=ag;e.prot=pr
            if kind!='end':
                recs+=[pack(a,b,1,0) for a,b in (e.converge(hubs[h]) if kind=='loop' else e.settle(hubs[h],fr[h][0]))]
            index[s,c]=addclip(f'{s}_{c}',recs)
            if isidle:
                for k,x in enumerate(exits):
                    if k==0:continue
                    exits[k]={t:addclip(f'{s}_{c}_x{k}_{t}',r) for t,r in x.items()}
                index[s,c,'exit']=exits
        rep.append((s,len(tilelist)-n0,len(stream)-b0,round((e.err/max(1,e.nf))**.5,1),e.maxd,e.parks,e.phases));print(*rep[-1],flush=True)
    print('tiles',len(tilelist),'=',len(tilelist)*32//1024,'KB; streams',len(stream)//1024,'KB; clips',len(clips))
    T=np.frombuffer(b''.join(tilelist),np.uint8).reshape(-1,8,8);pl=np.zeros((len(T),8,4),np.uint8)
    for b in range(4):pl[:,:,b]=np.packbits((T>>b)&1,axis=2)[:,:,0]
    pl.tofile('build/tiles.bin');open('build/streams.bin','wb').write(stream)
    nb=(len(stream)+16383)//16384;tb=STREAM_BANK+nb
    # tables
    order=['idle','appear','attack','strike','flare','guard','charge','die','act','act2','attack2','crit','finish','left','mid','right']
    h=open('src/video_data.h','w');c=open('src/video_data.c','w')
    h.write('/* generated by tools/encode.py */\n#ifndef VD_H\n#define VD_H\n')
    for i,s in enumerate(names):h.write(f'#define SET_{s.upper()} {i}\n')
    h.write(f'#define NSETS {len(names)}\n#define TILE_BANK0 {tb}\n#define SLOT0 {SLOT0}\n')
    for i,o in enumerate(order):h.write(f'#define CL_{o.upper()} {i}\n')
    h.write('''typedef struct{unsigned char bank;unsigned int addr;unsigned char n;}clip_t;
extern const clip_t clips[];extern const unsigned char set_pal[][16];extern const unsigned int set_clip[][16];
extern const unsigned int set_snap[][3];extern const unsigned int set_exit[];extern const unsigned int set_exit_tab[];\n#endif\n''')
    c.write('#include "video_data.h"\nconst clip_t clips[]={\n')
    for n,a,k in clips:c.write(f'{{{STREAM_BANK+(a>>14)},0x{0x8000|(a&16383):04X},{k}}}, /*{n}*/\n')
    c.write('};\nconst unsigned char set_pal[][16]={\n')
    for s in names:c.write('{'+','.join(map(str,open(f'build/frames/{s}.pal','rb').read()))+f'}}, /*{s}*/\n')
    c.write('};\nconst unsigned int set_clip[][16]={\n')
    for s in names:c.write('{'+','.join(str(index.get((s,o),0xFFFF)) for o in order)+'},\n')
    c.write('};\n/* snapshots: main hub (or left/mid/right), entry clip */\nconst unsigned int set_snap[][3]={\n')
    for s in names:
        if s.startswith('jun'):v=[index[s,x,'snap'] for x in('left','mid','right')]
        else:
            m='idle' if 'idle' in SETS[s] else list(SETS[s])[0];en=[x for x in SETS[s] if SETS[s][x][3]=='entry']
            v=[index[s,m,'snap'],index[s,en[0],'snap'] if en else 0xFFFF,0xFFFF]
        c.write('{'+','.join(map(str,v))+'},\n')
    tab=[];st=[]
    for s in names:
        if s.startswith('jun'):
            st.append(len(tab))
            for l in('left','mid','right'):
                for k in range(4):tab+=[index[s,l,'exit'][k][t]&0xFFFF for t in('left','mid','right')]
        elif (s,'idle','exit') in index:st.append(len(tab));tab+=[list(x.values())[0]&0xFFFF for x in index[s,'idle','exit']]
        else:st.append(0xFFFF)
    c.write('};\nconst unsigned int set_exit[]={'+','.join(map(str,st))+'};\nconst unsigned int set_exit_tab[]={'+','.join(map(str,tab))+'};\n')
    n=tb+(len(tilelist)+511)//512;print('rom banks',n,'of 250')
    if n>250:sys.exit(9)
if __name__=='__main__':main()
