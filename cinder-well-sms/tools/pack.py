"""builds cinderwell-source.zip"""
import zipfile,glob,os
z=zipfile.ZipFile('cinderwell-source.zip','w',zipfile.ZIP_DEFLATED,compresslevel=9)
F=['Makefile','README.md','MODDING.md','cinderwell.sms','tools/font1bpp.npy']+[f for d in('src','tools','tests','sim') for f in glob.glob(d+'/*') if os.path.isfile(f) and not f.endswith('.npy')]
F+=glob.glob('game/*.txt')+glob.glob('game/rooms/*.txt')+['build/'+x for x in('tiles.bin','streams.bin','audio.bin','ui_tiles.bin','sprites.bin')]
F+=glob.glob('build/frames/*.idx')+glob.glob('build/frames/*.pal')+[os.path.join(a,f) for a,_,b in os.walk('toolchain') for f in b if '__pycache__' not in a and not os.access(os.path.join(a,f),os.X_OK) or f.endswith(('.sh','.py'))]
for f in dict.fromkeys(F):
    if os.path.exists(f):z.write(f,'cinderwell/'+f)
z.close();print(os.path.getsize('cinderwell-source.zip')//1024,'KB',len(z.namelist()),'files')
