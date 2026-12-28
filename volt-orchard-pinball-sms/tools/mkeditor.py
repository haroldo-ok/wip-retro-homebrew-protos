#!/usr/bin/env python3
"""Builds editor.html: the visual table editor with every table's layout and picture inside."""
import glob, os, json, io, base64, sys
from PIL import Image
D=[]
for d in sorted(glob.glob('tables/*/')):
    n=os.path.basename(d.rstrip('/')); p='preview/%s.png'%n
    if not os.path.exists(p): sys.exit('*** run "make preview" first')
    im=Image.open(p).convert('RGB').crop((0,0,576,1344)).resize((192,448),0).convert('P',palette=Image.ADAPTIVE,colors=64); b=io.BytesIO(); im.save(b,'PNG')
    w=dict(l.split('=',1) for l in open(d+'table.ini') if l.startswith('name_')); nm=' '.join(v.strip() for v in w.values()).title()
    D.append(dict(id=n,name=nm,layout=open(d+'layout.txt').read(),img='data:image/png;base64,'+base64.b64encode(b.getvalue()).decode()))
h=open('editor/template.html').read().replace('/*DATA*/',json.dumps(D).replace('</','<\\/')); open('editor.html','w').write(h); print('editor.html',len(h)//1024,'KB')
