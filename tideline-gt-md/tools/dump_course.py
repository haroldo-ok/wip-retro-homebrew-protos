import sys,struct;sys.path.insert(0,'tools');import course
I={m:i for i,m in enumerate(course.MATS)}
for i,s in enumerate(course.sections()):
    s.update(course.STAGES[i]);b=course.build(i,s);T=course.terrain_nodes(b)
    with open(f'gen/course{i}.bin','wb') as f:
        f.write(struct.pack('<4i',b['M'],b['n'],int(b['fork']),i))
        for k in range(b['n']):
            f.write(struct.pack('<2f',b['X'][k],b['Y'][k]))
            for sd in T[k]:
                for d,h,x,y in sd:f.write(struct.pack('<2f2i',d,h,I[x],I[y]))
        f.write(struct.pack('<150f',*b['sep'][:150]))
