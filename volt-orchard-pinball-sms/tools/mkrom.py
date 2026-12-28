#!/usr/bin/env python3
"""mkrom.py CODE OUT DATA: joins code and data into a ROM with a valid SEGA checksum."""
import sys
code=open(sys.argv[1],'rb').read()
if len(code)!=32768: sys.exit('*** the program is %d bytes too big for its 32 KB'%(len(code)-32768))
rom=bytearray(code+open(sys.argv[3],'rb').read())
assert rom[0x7ff0:0x7ff8]==b'TMR SEGA' and len(rom)<1<<20
rom[0x7fff]=rom[0x7fff]&0xF0|0x0C                       # header size: 32 KB checksum range
s=sum(rom[:0x7ff0])&0xffff; rom[0x7ffa]=s&255; rom[0x7ffb]=s>>8
open(sys.argv[2],'wb').write(rom); print('ROM ok: %d KB, checksum %04X'%(len(rom)//1024,s))
