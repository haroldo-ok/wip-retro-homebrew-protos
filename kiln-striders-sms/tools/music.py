"""Turns the SFX into PSGlib streams, songs.py into and score tables for the in-game music engine."""
import songs
HDR='typedef struct {const unsigned char *lead,*third,*ch; unsigned char n,b,a,d,dly;} MSec;extern const MSec mu_sec[];extern const unsigned int mu_per[];extern const unsigned char mu_song[],mu_b[],mu_a[],mu_d[],mu_dn[],mu_dv[],env_lead[],env_bass[],env_arp[],env_harm[],env_echo[],env_rest[],sfx_shot[],sfx_big[],sfx_hit[],sfx_dash[],sfx_jump[],sfx_melee[],sfx_boom[],sfx_sel[],sfx_guard[],sfx_super[],sfx_item[],sfx_warn[];enum{M_GLAZE,M_SALT,M_NIGHT,M_CRUCIBLE,M_TITLE,M_ENDING,M_BOSS,M_WIN,M_LOSE};\n'
def per(n):
    p=round(3579545/(32*440*2**((n-69)/12)));assert 6<p<1024,('note out of chip range',n);return p
class S:
    def __init__(s):s.v=[None]*4;s.t=[None]*4   # None: write everything on the first frame, so loops restart cleanly
    def stream(s,frames,loop):
        o=[1] if loop else [];w=-1
        def flush(w):
            while w>=0:k=min(7,w);o.append(0x38+k);w-=k+1
        for fr in frames:
            b=[]
            for ch,(p,v) in enumerate(fr):
                if ch<3 and v<15 and p!=s.t[ch]:
                    b+=[0x80|ch<<5|p&15,0x40|p>>4];s.t[ch]=p
                if ch==3 and v<15 and p!=s.t[3]:b.append(0xE0|p);s.t[3]=p
                if v!=s.v[ch]:b.append(0x90|ch<<5|v);s.v[ch]=v
            if b:flush(w);w=-1;o+=b
            w+=1
        flush(w);o.append(0);return o
DR={'k':(6,[2,3,6,9,13]),'s':(5,[3,4,6,8,10,12,14]),'h':(4,[8,11,14]),'o':(4,[7,8,9,10,11,12,13,14])}
def events(q,cut=None):
    """[(note,len)] -> bytes, 0 = rest"""
    return [x for e in q if e for x in e]
JING={'mus_win':(7,[('C5:2 E5:2 G5:2 C6:3 B5:3 C6:4','C','walk','roll','k.k.k.s.k...s...')]),
      'mus_lose':(9,[('A5:2 G#5:2 G5:2 E5:2 C5:4 A4:4','Am','long','bell','k...k...k.......')])}
ENV={ # attenuation per frame, last value holds
 'lead':[4,2,2,2,3,3,3,4,4,4,4,5],'bass':[3,2,2,3,3,4,4,5,5,6,7,8,8,9,9,10,10,11,11,12,12,13,14,15],
 'arp':[6,6,7,8,8,9,9,10,10,11,11,12,12,13,13,14,14,15],'harm':[6,5,5,5,6,6,6,7],'echo':[8,8,8,9,9,9,10,10,11],'rest':[15]}
def score(arr):
    c='';seen={};secs=[];songt=[];ref={}
    def blob(pre,d):
        k=tuple(d)
        if k not in seen:seen[k]='%s%d'%(pre,len(seen));nonlocal_c.append(arr(seen[k],d).replace('const','static const',1))
        return seen[k]
    nonlocal_c=[];allsongs={**songs.SONGS,**JING}
    bk,ak,dk=list(songs.B),list(songs.A),list(songs.D)
    for d in JING.values():
        for x in d[1]:
            if x[4] not in songs.D:songs.D[x[4]]=x[4];dk.append(x[4])
    for name,(st,ss) in allsongs.items():
        songt.append((st,len(secs),len(ss),0 if name in JING else 1));R=[];t=0;good=[]
        for mel,ch,b,v,d in ss:
            C=songs.chords(ch);L=songs.line(mel) if mel else None;H=None
            if L:
                for i,x in enumerate(L):
                    if x and x[0]:
                        R.append((t+i,x[0]));r,sh=C[i//16]
                        if x[1]>=4 and i%8==0:good.append((x[0]-r)%12 in sh)
            if v=='harm':
                H=[]
                for i,x in enumerate(L):
                    if not x:continue
                    r,sh=C[i//16];h=x[0]-3 if x[0] else 0
                    while x[0] and (h-r)%12 not in sh:h-=1
                    assert h==0 or h>=45;H.append((h,x[1]))
                H=blob('ev',[z for x in H for z in x])
            L=blob('ev',events(L)) if L else '0'
            ro=blob('ch',[45+(r-9)%12+(128 if sh[1]==3 else 0) for r,sh in C])
            third=H or (L if v=='echo' else '0')
            secs.append('{%s,%s,%s,%d,%d,%d,%d,%d}'%(L,third,ro,len(C),bk.index(b),ak.index(v) if v in ak else 0,dk.index(d),3 if v=='echo' else 0));t+=len(C)*16
        ref[name]=(st,t,R);print('%-13s %5.1fs loop, %d%% of long strong notes are chord tones'%(name,t*st/60,100*sum(good)/max(1,len(good))))
    per(45);per(99)
    c+=arr('mu_per',[per(n) for n in range(45,100)],'unsigned int')
    c+=''.join(arr('env_'+k,(v+[v[-1]]*24)[:24]) for k,v in ENV.items())
    num=lambda p:[255 if x=='.' else 254 if x=='-' else int(x) for x in p.split()]
    c+=arr('mu_b',sum([num(songs.B[k]) for k in bk],[]))+arr('mu_a',sum([num(songs.A[k]) for k in ak],[]))
    c+=arr('mu_d',sum([['.ksho'.index(x) for x in songs.D[k]] for k in dk],[]))
    c+=arr('mu_dn',[0]+[DR[x][0] for x in 'ksho'])+arr('mu_dv',sum([(v+[15]*8)[:8] for v in [[15]]+[DR[x][1] for x in 'ksho']],[]))
    c+=''.join(nonlocal_c)
    c+='const MSec mu_sec[]={%s};\nconst unsigned char mu_song[]={%s};\n'%(','.join(secs),','.join(str(x) for q in songt for x in q))
    import json;json.dump(ref,open('gen/score.json','w'))
    return c
def build(arr):
    def sfx(tone=None,noise=None,n=10):
        fr=[]
        for i in range(n):
            a=tone(i) if tone else (0,15);z=noise(i) if noise else (0,15);fr.append([(0,15),(0,15),(max(1,min(1023,int(a[0]))),min(15,int(a[1]))),(z[0],min(15,int(z[1])))])
        fr.append([(0,15),(0,15),(1,15),(0,15)]);s=S();s.v=[15,15,None,None];return s.stream(fr,False)
    out={'sfx_shot':sfx(lambda i:(120+i*28,2+i),None,9),'sfx_big':sfx(lambda i:(420-i*18+(i&1)*90,1+i//2),lambda i:(5,3+i//2),20),
     'sfx_hit':sfx(lambda i:(300+(i*137)%240,3+i),lambda i:(4,1+i),10),'sfx_dash':sfx(None,lambda i:(4 if i>4 else 5,4+i//2),18),
     'sfx_jump':sfx(lambda i:(520-i*26,3+i//2),None,16),'sfx_melee':sfx(lambda i:(90+(i%3)*45,2+i//2),lambda i:(4,3+i//2),14),
     'sfx_guard':sfx(lambda i:(70+(i&1)*12,2+i//2),lambda i:(4,6+i),14),'sfx_super':sfx(lambda i:(700-i*20+(i%3)*30,1+(i//10)),lambda i:(6,8-i//5),30),'sfx_item':sfx(lambda i:([214,170,143,107][min(3,i//4)],3+(i%4)*2),None,18),
     'sfx_warn':sfx(lambda i:(95 if i%4<2 else 80,4+i//4),None,12),
     'sfx_boom':sfx(lambda i:(500+i*14,3+i//4),lambda i:(6 if i%6<4 else 5,i//4),50),'sfx_sel':sfx(lambda i:(200 if i<4 else 134,3+i//2),None,12)}
    print('sfx bytes',sum(map(len,out.values())));return score(arr)+''.join(arr(k,v) for k,v in out.items())
