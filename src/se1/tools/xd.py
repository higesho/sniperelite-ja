# 使い方: dis.py xref <hex>... | dis.py f <hex> [n] | dis.py calls <hex>
import sys,pefile,struct,capstone,os,bisect,pickle
P=os.path.join(os.path.dirname(__file__),'..','orig','SniperElite.exe')
d=open(P,'rb').read();p=pefile.PE(data=d,fast_load=True);B=0x400000
img=bytearray(p.get_memory_mapped_image());T0,T1=0x1000,0x1000+0x2e57dd
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
def s_at(a):
    o=a-B
    if not(0x2e7000<=o<len(img)):return ''
    e=img.find(b'\0',o);t=bytes(img[o:min(e,o+60)])
    if len(t)==1 and img[o+1]==0:
        t=b'';q=o
        while img[q] or img[q+1]:
            t+=bytes([img[q]]);q+=2
            if len(t)>40:break
        return 'L"%s"'%t.decode('latin1') if t.isascii() else ''
    return '"%s"'%t.decode() if len(t)>2 and all(32<=c<127 or c in(9,10) for c in t) else ''
def fstart(a):
    o=a-B
    while o>T0:
        if img[o-1] in(0x90,0xcc) and img[o-2] in (0x90,0xcc,0xc3) and o%16==0:return o+B
        if o%16==0 and img[o-1]==0xc3:return o+B
        o-=1
def show(a,n=120):
    k=0
    for i in md.disasm(bytes(img[a-B:a-B+n*8]),a):
        c=''
        for op in i.op_str.replace('[',' ').replace(']',' ').replace(',',' ').split():
            if op.startswith('0x'):
                v=int(op,16)
                if v>0x6e7000: c+=' '+s_at(v)
        print('%x  %-7s %s%s'%(i.address,i.mnemonic,i.op_str,'  ;'+c if c.strip() else ''))
        k+=1
        if k>=n :break
        pass
def xref(v):
    pat=struct.pack('<I',v);r=[];o=img.find(pat,T0)
    while 0<=o<T1: r.append(o+B);o=img.find(pat,o+1)
    return r
def calls(v):
    r=[]
    o=T0
    for op in(0xe8,0xe9):
        o=img.find(bytes([op]),T0)
        while 0<=o<T1:
            if (o+5+struct.unpack_from('<i',img,o+1)[0])==v-B:r.append(o+B)
            o=img.find(bytes([op]),o+1)
    return r
if __name__=='__main__':
    c=sys.argv[1]
    if c=='f': show(int(sys.argv[2],16),int(sys.argv[3]) if len(sys.argv)>3 else 120)
    else:
        for a in sys.argv[2:]:
            v=int(a,16);print(a,s_at(v));
            for x in (xref if c=='xref' else calls)(v): f=fstart(x);print('   %x in %x'%(x,f or 0))
