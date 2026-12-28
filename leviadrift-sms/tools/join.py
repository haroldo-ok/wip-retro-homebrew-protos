# fixed 32 KB (code, checksummed) + data banks 2-18, padded to a 512 KB cartridge
f=open('fixed.sms','rb').read(); assert len(f)==32768,len(f)
r=(f+open('banks.bin','rb').read()).ljust(524288,b'\xff'); assert len(r)==524288
open('Leviadrift.sms','wb').write(r); print('Leviadrift.sms',len(r))
