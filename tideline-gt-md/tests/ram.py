import re,sys
def syms():
    d={}
    for l in open('out/release/symbol.txt'):
        p=l.split()
        if len(p)>2:d[p[2].split('.')[0]]=int(p[0],16)
    return d
def rd(f,a,n,S=syms()):
    b=open(f,'rb').read();a=S[a] if isinstance(a,str) else a;a&=0xFFFF;return int.from_bytes(bytes(b[(a+i)^1] for i in range(n)),'big')
if __name__=='__main__':
    for f in sys.argv[2:]:print(f,' '.join(f'{v.split(":")[0]}={rd(f,v.split(":")[0],int(v.split(":")[1]) if ":" in v else 2)}' for v in sys.argv[1].split(',')))
