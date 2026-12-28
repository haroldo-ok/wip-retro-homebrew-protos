"""Reads tables/NAME/layout.txt - the one description of a table that the game, the art
tools and the editor (editor.html) all share. Every error names the line to fix."""
import sys
KEYS={'rod':6,'wall':6,'shape':0,'bumper':2,'target':2,'upper':3,'ramp1':0,'ramp2':0,'sensor':0,'hole':2,'out':2}
SENSORS=dict(lane1=1,lane2=2,lane3=3,hole=5,outlane1=7,inlane1=8,loop_left=9,ramp1=10,ramp2=11,loop_right=4,outlane2=7,inlane2=8)
class Layout: pass
def load(d):
    f=d.rstrip('/')+'/layout.txt'; o=Layout(); o.f=f
    o.solid=[];o.rods=[];o.bumper=[];o.target=[];o.upper=None;o.ramp={};o.sensor=[];o.hole=o.out=None
    def stop(m): sys.exit('\n*** %s, line %d: %s\n'%(f,n,m))
    def nums(l):
        try: v=[float(x) for x in l]
        except ValueError: stop('expected numbers, found "%s"'%' '.join(l))
        return [int(x) if x==int(x) else x for x in v]
    n=0
    for n,l in enumerate(open(f),1):
        w=l.split('#')[0].split()
        if not w: continue
        k,a=w[0],w[1:]
        if k not in KEYS: stop('"%s" is not a part. Use: %s'%(k,' '.join(KEYS)))
        if KEYS[k] and len(a)!=KEYS[k]: stop('"%s" needs %d values'%(k,KEYS[k]))
        if k in('rod','wall'): (o.rods if k=='rod' else o.solid).append((a[0],'rod',nums(a[1:])))
        elif k=='shape':
            v=nums(a[1:]); 
            if len(v)<7 or len(v)%2==0: stop('a shape needs a name, a corner radius and at least three x y points')
            o.solid.append((a[0],'shape',v))
        elif k=='bumper':
            v=nums(a); 
            if v[0]%8 or v[1]%8: stop('bumpers must sit on multiples of 8')
            o.bumper.append(tuple(v))
        elif k=='target':
            v=nums(a)
            if v[0]%8 or v[1]%8!=3: stop('a target needs x = a multiple of 8, and y = a multiple of 8 plus 3 (such as 227)')
            o.target.append(tuple(v))
        elif k=='upper':
            if a[2] not in('left','right'): stop('write left or right after the position')
            x,y=nums(a[:2]); q=34 if a[2]=='right' else 6
            if (x-q)%8 or (y-22)%8 or y>198: stop('the upper flipper needs x = %d plus a multiple of 8, and y = 22 plus a multiple of 8, up to 198'%q)
            o.upper=(x,y,a[2])
        elif k in('ramp1','ramp2'):
            if a==['mirror']: o.ramp[k]='mirror'; continue
            p=[]
            for t in a:
                c=t.startswith('~'); q=t.lstrip('~').split(',')
                if len(q)!=2: stop('ramp points look like 39.5,226 (a ~ in front marks the corner of a curve)')
                p.append((c,*nums(q)))
            if len(p)<2 or p[0][0] or p[-1][0]: stop('a ramp must start and end on a normal point')
            o.ramp[k]=p
        elif k=='sensor':
            if not a or a[0] not in SENSORS: stop('"%s" is not a sensor. Use: %s'%(a[0] if a else '',' '.join(SENSORS)))
            v=nums(a[1:])
            if len(v) not in(4,5): stop('a sensor needs x from, x to, y from, y to and optionally a speed')
            v=[int(x) for x in v]+[0]*(5-len(v))
            if v[1]>191 or v[3]>447 or v[0]>v[1] or v[2]>v[3]: stop('x must be 0-191, y 0-447, and "from" before "to"')
            o.sensor.append((a[0],v))
        else: setattr(o,k,tuple(int(x) for x in nums(a)))
    if len(o.bumper)!=3 or len(o.target)!=4: stop('a table needs exactly 3 bumpers and 4 targets')
    if len(o.ramp)!=2: stop('a table needs ramp1 and ramp2')
    if not o.hole or not o.out: stop('"hole" and "out" are missing')
    for s in SENSORS:
        if s not in [q[0] for q in o.sensor]: stop('the sensor "%s" is missing'%s)
    return o
def curve(p,n=40):              # ramp points -> dense polyline; ~ points bend the line towards them
    r=[p[0][1:]]; i=1
    while i<len(p):
        if p[i][0]:
            a,b,c=r[-1],p[i][1:],p[i+1][1:]
            r+=[tuple((1-t/(n-1))**2*u+2*(t/(n-1))*(1-t/(n-1))*v+(t/(n-1))**2*w for u,v,w in zip(a,b,c)) for t in range(n)]; i+=2
        else: r.append(p[i][1:]); i+=1
    return r
