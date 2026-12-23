"""検索式の署名を SniperElite.exe（.text は平文）から作る → src/sigs.h
 (名前, 目的の番地, 種類, オペランドの値)  種類 0=関数の先頭 / 2=先頭から v バイト目 / 1=命令の中の 4 バイト値（変数の番地）"""
import capstone,struct,os,pefile
from capstone.x86 import *
os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
P=pefile.PE('../SniperElite.exe',fast_load=True); B=0x400000; M=P.get_memory_mapped_image(); s=P.sections[0]; T0=B+s.VirtualAddress; T1=T0+s.Misc_VirtualSize; TX=M[T0-B:T1-B]; END=B+P.OPTIONAL_HEADER.SizeOfImage
cs=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32); cs.detail=True
SIG=[('WRAP',0x40f280,0,0),('HYPH',0x40f9d1,2,8)]
def ins(a,n=60):
    r=[]
    for i in cs.disasm(M[a-B:a-B+n*8],a):
        r.append(i)
        if len(r)>=n: break
    return r
def masked(i):
    b=list(i.bytes); m=[1]*len(b)
    if i.group(X86_GRP_CALL) or i.group(X86_GRP_JUMP):
        if len(b)>=5 and b[0] in(0xe8,0xe9): m[1:5]=[0]*4
        elif len(b)==6 and b[0]==0x0f: m[2:6]=[0]*4
    for off,sz in((i.disp_offset,i.disp_size),(i.imm_offset,i.imm_size)):
        if off and sz==4:
            v=struct.unpack_from('<I',bytes(b),off)[0]
            if B<=v<END: m[off:off+4]=[0]*4
    return b,m
def hits(p,m):
    import re
    rx=b''.join(re.escape(bytes([c])) if k else b'.' for c,k in zip(p,m)); return [x.start() for x in re.finditer(b'(?='+rx+b')',TX,re.S)]
out=[]
for n,a,k,v in SIG:
    L=ins(a); tgt=0
    if k==2: tgt=v
    elif k:
        # 目的の値を持つ最初の命令まで進む
        for q in range(12):
            b=bytes(L[q].bytes); o=b.find(struct.pack('<I',v))
            if o>=0: tgt=sum(len(x.bytes) for x in L[:q])+o; break
        else: raise SystemExit('値がない '+n)
    p=[];m=[]
    for i in L:
        x,y=masked(i); p+=x;m+=y
        if len(p)>=max(tgt+4,20) and sum(m)>=14 and hits(p,m)==[a-T0]: break
    else: raise SystemExit('一意にならない '+n)
    out.append((n,' '.join('%02x'%c if j else '??' for c,j in zip(p,m)),tgt,k,a)); print(n,len(p),sum(m))
with open('src/sigs.h','w',encoding='utf-8') as f:
    f.write('/* tools/mksig.py が作る。手で直さない */\n#pragma once\ntypedef struct { const char *name, *pat; int off, kind; } Sig;\nenum { '+', '.join('S_'+o[0] for o in out)+', S_COUNT };\n#ifdef SIGS_TABLE\nstatic const Sig g_sigs[S_COUNT] = {\n')
    for n,p,t,k,a in out: f.write('    { "%s", "%s", %d, %d },\n'%(n,p,t,k))
    f.write('};\n#endif\n')
