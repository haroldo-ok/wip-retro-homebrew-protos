import sys;sys.path[:0]=['tests','tools']
import ctypes,re,numpy as np
from PIL import Image
UP,DN,LT,RT,B1,B2=1,2,4,8,16,32
class Emu:
    def __init__(s,rom='embershell.sms',noi='gen/game.noi',pal=0,keep=False):
        s.S={m[1]:int(m[2],16) for m in re.finditer(r'DEF _(\w+) 0x([0-9A-F]+)',open(noi).read())}
        s.L=ctypes.CDLL('web/emu.so');P=ctypes.POINTER(ctypes.c_uint8)
        for f in('rom_ptr','ram_ptr','vram_ptr','sram_ptr'): getattr(s.L,f).restype=P
        s.L.fb_ptr.restype=ctypes.POINTER(ctypes.c_uint32);s.L.snd_ptr.restype=ctypes.POINTER(ctypes.c_float)
        d=open(rom,'rb').read();ctypes.memmove(s.L.rom_ptr(),d,len(d))
        if not keep: ctypes.memset(s.L.sram_ptr(),0,32768)
        s.L.set_pal(pal);s.L.reset(len(d),ctypes.c_float(44100));s.ram=s.L.ram_ptr();s.n=0;s.aud=None;s.sink=None
    def f(s,k=0,n=1):
        for _ in range(n):
            s.L.frame(k,1);s.n+=1;m=s.L.snd_n()
            if s.aud is not None: s.aud.append(np.ctypeslib.as_array(s.L.snd_ptr(),(m,)).copy())
            if s.sink: s.sink(s)
    def b(s,n,o=0): return s.ram[s.S[n]-0xC000+o]
    def w(s,n,o=0): v=s.b(n,o)|s.b(n,o+1)<<8;return v-65536 if v>32767 else v
    def set(s,n,v,o=0): s.ram[s.S[n]-0xC000+o]=v&255
    def img(s): return Image.fromarray(np.ctypeslib.as_array(s.L.fb_ptr(),(192,256)).copy().view(np.uint8).reshape(192,256,4)[...,:3])
    def tap(s,k,n=6,g=10): s.f(k,n);s.f(0,g)
    def until(s,st,press=0,mx=900):
        for _ in range(mx):
            if s.b('state')==st: return
            s.f(B1 if press and s.n%20<6 else 0)
        raise SystemExit(f'stuck in state {s.b("state")} waiting for {st}')
    def to_map(s):
        s.f(0,60);s.tap(B1)
        s.until(7)
        s.f(0,30)
    def enter(s,l):
        s.set('sv',11,1);s.set('sv',l,2);s.f(0,5);s.tap(B1)
        s.until(2,1)
def sheet(ims,fn,c=4,z=1.5):
    r=(len(ims)+c-1)//c;o=Image.new('RGB',(256*c,192*r))
    for i,a in enumerate(ims):o.paste(a,(i%c*256,i//c*192))
    o.resize((int(256*c*z),int(192*r*z))).save(fn)
