import struct,zlib
def load(p):
    d=open(p,'rb').read()
    if d[:8]==b'AsuraZlb': d=b''+zlib.decompress(d[20:])
    return d
def chunks(d):
    p=8
    while p+16<=len(d):
        t=d[p:p+4]; n,v,f=struct.unpack_from('<III',d,p+4)
        if n<16: break
        yield p,t,n,v,f
        p+=n
def htxt(d,p):
    n,v,f=struct.unpack_from('<III',d,p+4)
    cnt,h,sz=struct.unpack_from('<III',d,p+16)
    q=p+28; out=[]
    for i in range(cnt):
        k,l=struct.unpack_from('<II',d,q); q+=8
        out.append((k,d[q:q+l*2-2].decode('utf-16le'))); q+=l*2
    q0=q
    return cnt,h,sz,out,q
