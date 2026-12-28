"""ihx + data banks -> 1 MB ROM. Fails loudly if any code bank overflows or the ROM would pass 1 MB."""
import re
MB=1<<20
rom=bytearray(b'\xff'*32768+open('banks.bin','rb').read()); assert len(rom)==MB,len(rom)
hi=0; top={}
for l in open('game.ihx'):
    b=bytes.fromhex(l.strip()[1:]); n,a,t,d=b[0],b[1]<<8|b[2],b[3],b[4:-1]
    if t==4: hi=(d[0]<<8|d[1])<<16
    if t==0 and n:
        A=hi|a; bank=A>>16; off=A&0xFFFF
        if bank==0:
            if 0x4000<=off<0x7F80: raise SystemExit('resident code past 16K: %x'%off)
            p=off
        else: assert 0x4000<=off and off+n<=0x8000-(128 if bank==1 else 0),'bank %d overflow at %x'%(bank,off); p=bank*16384+off-0x4000
        rom[p:p+n]=d; top[bank]=max(top.get(bank,0),(off&0x3FFF)+n) if off<0x7F80 or bank else top.get(bank,0)
assert rom[0x7FF0:0x7FF8]==b'TMR SEGA'
rom[0x7FFF]=rom[0x7FFF]&0xF0|0xC; s=sum(rom[:0x7FF0])&0xFFFF; rom[0x7FFA]=s&255; rom[0x7FFB]=s>>8
assert len(rom)==MB; open('Brinewing.sms','wb').write(rom)
print('ROM %d bytes; code used of 16384:'%len(rom),{'bank %d'%k:v for k,v in sorted(top.items())})
a={k:int(v,16) for v,k in re.findall(r'([0-9A-F]{8})\s+([sl]__(?:DATA|INITIALIZED))',open('game.map').read())}
end=max(a['s__DATA']+a['l__DATA'],a['s__INITIALIZED']+a['l__INITIALIZED']); assert end<=0xC800,'RAM runs into the sprite list: %x'%end
print('RAM free below the sprite list: %d bytes'%(0xC800-end))
