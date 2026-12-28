"""make try ROOM=altar -> cinderwell-try.sms, where every door leads to that room"""
import sys,json,zlib
r=bytearray(open('cinderwell.sms','rb').read());ids=json.load(open('build/content/where.json'))['rooms'];n=(sys.argv[1:] or [''])[0]
if n not in ids:raise SystemExit('usage: make try ROOM=name   with one of: '+' '.join(ids))
i=250*16384;x=json.loads(zlib.decompress(r[i+10:i+10+int.from_bytes(r[i+6:i+10],'little')]))
r[next(k['off'] for k in x['numbers'] if k['group']=='testing')]=ids.index(n)+1
s=sum(r[:0x7FF0])&0xFFFF;r[0x7FFA]=s&255;r[0x7FFB]=s>>8
open('cinderwell-try.sms','wb').write(r);print(f'cinderwell-try.sms: every door leads to "{n}"')
