import json,struct,collections
from asura import *
F=[('Menu','Text/Menu/Menu_En.asr'),('Platform','Text/Menu/Platform/Platform_Menu_En.asr'),('Cutscene','Text/Cutscene/Cutscene_En.asr'),('Objectives','Text/Objectives/Objectives_En.asr'),('DLC','Text/DLC_IR_1/DLC_IR_1_En.asr'),('Network','Text/Network/Network_En.asr'),('ToolText','Text/ToolText/ToolText_En.asr'),('Credits','Text/Credits/Credits_En.asr')]
res=[]
for tag,p in F:
    d=load(p)
    for o,t,n,v,f in chunks(d):
        cnt,h,sz,out,q=htxt(d,o)
        e=d.index(b'\0',q); e+= (4-(e-q)%4)
        lsz=struct.unpack_from('<I',d,e)[0]
        lab=d[e+4:e+4+lsz].split(b'\0')
        assert len(lab)-1==cnt,(tag,len(lab),cnt)
        for i,(k,s) in enumerate(out): res.append(dict(f=tag,h=f'{k:08x}',l=lab[i].decode('latin1'),en=s))
json.dump(res,open('_jp/text/src.json','w',encoding='utf-8'),ensure_ascii=False,indent=0)
c=collections.Counter(r['f'] for r in res); ne=collections.Counter(r['f'] for r in res if r['en'].strip())
print(c,ne); u=set(r['en'] for r in res if r['en'].strip()); print(len(u),sum(len(x) for x in u))
with open('_jp/work/all.txt','w',encoding='utf-8') as g:
    for r in res:
        if r['en'].strip(): g.write(f"{r['f']}|{r['l']}|{r['en']!r}\n")
