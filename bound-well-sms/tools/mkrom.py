# splice code + mask dictionary + tables + sprites + views; fix SEGA header/checksum
rom=bytearray(16384);top=0
for l in open('build/game.ihx'):
    n=int(l[1:3],16);a=int(l[3:7],16);t=l[7:9]
    if t=='00':
        for i in range(n):
            if a+i<0x7FE0 and not 0x3FE0<=a+i<0x4000:
                assert a+i<16384,hex(a+i); rom[a+i]=int(l[9+2*i:11+2*i],16);top=max(top,a+i)
rd=lambda n:open('build/'+n,'rb').read()
d=bytearray(rd('dict.bin'));assert len(d)==0x3FC0;d+=bytes(16384-len(d));rom+=d
for n in('table.bin','spr.bin'):
    b=rd(n);assert len(b)<=16384;rom+=b+bytes(16384-len(b))
rom+=rd('views.bin');rom+=b'\xff'*(4*1024*1024-len(rom));assert len(rom)==4*1024*1024
rom[0x7FF0:0x8000]=b'TMR SEGA\0\0\0\0\x99\x99\x00\x4C'
c=sum(rom[:0x7FF0])&0xFFFF;rom[0x7FFA]=c&255;rom[0x7FFB]=c>>8
open('build/boundwell.sms','wb').write(rom);assert top<0x3FE0;print('code top',hex(top),'checksum',hex(c))
