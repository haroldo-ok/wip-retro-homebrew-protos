# Runs the game + bot inside independent emulators through the libretro API
from kit import *
CORES={'gpgx':'/tmp/gpgx/genesis_plus_gx_libretro.so','gear':'/tmp/gears/platforms/libretro/gearsystem_libretro.so'}
PALV={b'genesis_plus_gx_region_detect':b'pal',b'gearsystem_timing':b'PAL (50 Hz)'}
class GI(ctypes.Structure): _fields_=[('path',ctypes.c_char_p),('data',ctypes.c_char_p),('size',ctypes.c_size_t),('meta',ctypes.c_char_p)]
class Var(ctypes.Structure): _fields_=[('k',ctypes.c_char_p),('v',ctypes.c_char_p)]
class LR(Emu):
    def __init__(s,core,rom='embershell.sms',noi='gen/game.noi',pal=0,sram=None):
        s.S={m[1]:int(m[2],16) for m in re.finditer(r'DEF _(\w+) 0x([0-9A-F]+)',open(noi).read())}
        s.L=L=ctypes.CDLL(CORES[core]);s.fmt=0;s.keys=0;s.n=0;s.aud=None;s.sink=None;s.im=None
        ENV=ctypes.CFUNCTYPE(ctypes.c_bool,ctypes.c_uint,ctypes.c_void_p);VID=ctypes.CFUNCTYPE(None,ctypes.c_void_p,ctypes.c_uint,ctypes.c_uint,ctypes.c_size_t);AU=ctypes.CFUNCTYPE(None,ctypes.c_int16,ctypes.c_int16);AB=ctypes.CFUNCTYPE(ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t);IP=ctypes.CFUNCTYPE(None);IS=ctypes.CFUNCTYPE(ctypes.c_int16,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint)
        s.dir=ctypes.create_string_buffer(b'/tmp')
        def env(c,d):
            c&=0xffff
            if c==10: s.fmt=ctypes.cast(d,ctypes.POINTER(ctypes.c_int))[0];return True
            if c in(9,31,30): ctypes.cast(d,ctypes.POINTER(ctypes.c_void_p))[0]=ctypes.addressof(s.dir);return True
            if c==15 and pal:
                v=ctypes.cast(d,ctypes.POINTER(Var))[0]
                if v.k in PALV: ctypes.cast(d,ctypes.POINTER(Var))[0].v=PALV[v.k];return True
            return False
        def vid(d,w,h,p):
            if d:
                a=np.frombuffer(ctypes.string_at(d,p*h),np.uint8).reshape(h,p)
                if s.fmt==1: s.im=a.reshape(h,-1,4)[:,:w,2::-1].copy()
                else: q=a.copy().view(np.uint16)[:,:w];s.im=np.stack([(q>>11)*8,(q>>5&63)*4,(q&31)*8],-1).astype(np.uint8)
        MAP={4:UP,5:DN,6:LT,7:RT,0:B1,8:B2}
        def ist(port,dev,idx,i): return 1 if port==0 and MAP.get(i,0)&s.keys else 0
        s.cb=[ENV(env),VID(vid),AU(lambda a,b:None),AB(lambda d,n:n),IP(lambda:None),IS(ist)]
        for f,c in zip(('environment','video_refresh','audio_sample','audio_sample_batch','input_poll','input_state'),s.cb): getattr(L,'retro_set_'+f)(c)
        L.retro_init();d=open(rom,'rb').read();s.g=GI(rom.encode(),d,len(d),None);L.retro_load_game.restype=ctypes.c_bool;assert L.retro_load_game(ctypes.byref(s.g)),'load failed'
        L.retro_get_memory_data.restype=ctypes.POINTER(ctypes.c_uint8);L.retro_get_memory_size.restype=ctypes.c_size_t
        s.ram=L.retro_get_memory_data(2)
    def f(s,k=0,n=1):
        for _ in range(n): s.keys=k;s.L.retro_run();s.n+=1
    def img(s): return Image.fromarray(s.im).resize((256,192),0) if s.im.shape[:2]!=(192,256) else Image.fromarray(s.im)
if __name__=='__main__':
    import bot2
    core,pal,ls=sys.argv[1],int(sys.argv[2]),[int(x) for x in sys.argv[3].split(',')];ims=[]
    for l in ls:
        e=LR(core,pal=pal);e.f(0,2);print(core,'PAL' if pal else 'NTSC','ram' if e.ram else 'NO RAM',end=' ')
        e.ram=e.L.retro_get_memory_data(2);e.to_map();ims.append(e.img());e.enter(l);n=[0]
        def hook(q):
            n[0]+=1
            if n[0]==240: ims.append(q.img())
        r=bot2.play(e,l,log=lambda *a:None,hook=hook);print(l,r,'game pal flag',e.b('pal'),flush=True);e.f(0,200);ims.append(e.img());e.L.retro_unload_game();e.L.retro_deinit()
    sheet(ims,f'shots/o_{core}{pal}.png',3,1)
