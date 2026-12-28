# contact sheet of exterior shots of given scenes -> shots/x.png
import subprocess,sys
want=[int(x) for x in sys.argv[1:]]
m=[l.split() for l in open('gen/meta.txt')];art={int(w[1]) for w in m if w[0]=='art'};cuts=sorted((int(w[1]),int(w[2])) for w in m if w[0]=='cut');c0=[c for c,_ in cuts]
nx=lambda c:min([x for x in c0 if x>c]+[c+20])
ids=[c+(nx(c)-c)*6//10 for c,p in cuts if p in want and c not in art]
subprocess.run(['python3','tools/sheet.py','shots/x.png']+list(map(str,ids)))
