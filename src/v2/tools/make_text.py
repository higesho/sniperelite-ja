# 訳文（text/ja.json: {"ファイル|識別名": "訳"}）から build/text.bin を作る
import json,struct,sys,os
J=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FN=dict(Menu='menu',Platform='platform_menu',Cutscene='cutscene',Objectives='objectives',DLC='dlc_ir_1',Network='network',ToolText='tooltext',Credits='credits')
def fnv(s):
    h=2166136261
    for c in s.lower().encode(): h=((h^c)*16777619)&0xffffffff
    return h
src=json.load(open(J+'/text/src.json',encoding='utf-8'))
out={}
if 'pseudo' in sys.argv:
    import re
    base='これは折り返しと字形を確かめるための仮の日本語です。長い文は途中で改行されます「鉤括弧」や、句読点、カタカナのスナイパーライフル、漢字の狙撃手も入ります。'
    for r in src:
        e=r['en'].rstrip('\0')
        if r['f']=='Credits' or 'JAPANESE_CHAR' in r['l'] or len(e)<6: continue
        toks=re.findall(r'%[-0-9.]*[a-zA-Z]|[\ue000-\uf8ff]|\n',e)
        n=max(2,int(len(e)*.5)); s=(base*(n//len(base)+1))[:n]
        if n>30: s='番%d'%src.index(r)+s
        out[(fnv(FN[r['f']]),int(r['h'],16))]=s+''.join(toks)
else:
    ja=json.load(open(J+'/text/ja.json',encoding='utf-8'))
    for r in src:
        t=ja.get(r['f']+'|'+r['l'])
        if t is not None and t!=r['en'].rstrip('\0'): out[(fnv(FN[r['f']]),int(r['h'],16))]=t
ents=b'';body=b'';off=0
for (f,k),t in sorted(out.items()):
    b=t.encode('utf-16le'); n=len(b)//2; ents+=struct.pack('<4I',f,k,off,n); body+=b; off+=n
os.makedirs(J+'/build',exist_ok=True)
open(J+'/build/text.bin','wb').write(struct.pack('<I',len(out))+ents+body)
print(len(out),'strings')
