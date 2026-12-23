import sys,struct,os,json
sys.path.insert(0,os.path.dirname(__file__));from asr import chunks
R=os.path.join(os.path.dirname(__file__),'..')
def parse(fn):
    out=[]
    for o,t,n,v,g,b in chunks(open(fn,'rb').read()):
        h=0
        if t=='LTXT': c,=struct.unpack_from('<I',b);q=4
        elif t=='PTXT':
            pid,c,z=struct.unpack_from('<III',b);q=12;e=b.index(b'\0',q);nm=b[q:e].decode();q+=((e-q)+4)&~3
        elif t=='HTXT': c,=struct.unpack_from('<I',b);q=4
        else: print('?',fn,t,n);continue
        for i in range(c):
            if t=='HTXT': h,=struct.unpack_from('<I',b,q);q+=4
            l,=struct.unpack_from('<I',b,q);q+=4
            s=b[q:q+l*2].decode('utf-16le');q+=l*2
            if t=='HTXT' and q&3 and False:q=(q+3)&~3
            out.append((t,i,h,s.rstrip('\0')))
        print(fn,t,c,'残り',len(b)-q)
    return out
if __name__=='__main__':
    al={}
    for f in('English','PC_Text_Eng','RadioEng','SM_Eng','SSpk_Eng'):
        try: r=parse(os.path.join(R,'orig',f+'.asr'))
        except Exception as e: print(f,repr(e));continue
        al[f]=r;print(f,len(r),sum(len(x[3]) for x in r))
    json.dump(al,open(os.path.join(R,'work','all.json'),'w',encoding='utf-8'),ensure_ascii=False,indent=0)
