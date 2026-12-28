c=open('gen/code.sms','rb').read();assert len(c)<=65536,len(c)
c=c.ljust(65536,b'\xff')
b=[16384-len(c[i:i+16384].rstrip(b'\xff\x00')) for i in range(0,65536,16384)];print('free bytes: fixed',b[0]+b[1],' combat',b[2],' menus',b[3])
d=open('gen/data.bin','rb').read();assert len(d)==124*16384,len(d);open('kilnstriders.sms','wb').write(c+d)
