# text/out/*.tsv + text/fixes.tsv(識別名または番号<TAB>訳) + キー名 + クレジット → text/ja.json
import json,re,os,glob
import chunk as C
J=C.J; us=C.build(); T={}
for f in sorted(glob.glob(J+'/text/out/c*.tsv')):
    for l in open(f,encoding='utf-8-sig'):
        p=l.rstrip('\r\n').split('\t')
        if len(p)>=2 and p[0].strip().isdigit(): T[int(p[0])]=p[-1]
def clean(t):
    t=re.sub(r'…+|・{3,}|\.{3,}|‥+','‥‥',t.strip())
    t=t.replace('〜','～').replace('—','―').replace('゠','＝')
    t=re.sub(r'(?<=[ぁ-んァ-ヶ一-龥])!','！',t); t=re.sub(r'(?<=[ぁ-んァ-ヶ一-龥])\?','？',t)
    return t
unesc=lambda s:re.sub(r'<([0-9a-f]{4})>',lambda m:chr(int(m[1],16)),s).replace('\\n','\n')
KEY={'Left Alt':'左Alt','Left Ctrl':'左Ctrl','Left Shift':'左Shift','Left Windows':'左Windows','Right Alt':'右Alt','Right Ctrl':'右Ctrl','Right Shift':'右Shift','Right Windows':'右Windows','Left':'←','Right':'→','Up':'↑','Down':'↓','Mouse Down':'マウス下','Mouse Left':'マウス左','Mouse Right':'マウス右','Mouse Up':'マウス上','Mouse Wheel Down':'ホイール下','Mouse Wheel Up':'ホイール上','Key Unset':'未設定','Numpad Add':'テンキー+','Numpad Divide':'テンキー/','Numpad Multiply':'テンキー*','Numpad Point':'テンキー.','Numpad Subtract':'テンキー-','Numpad Seperator':'テンキー区切り'}
CR={}
for l in open(J+'/text/credits_ja.tsv',encoding='utf-8'):
    p=l.rstrip('\n').split('\t')
    if len(p)==2: CR[p[0]]=p[1]
fx={}
if os.path.exists(J+'/text/fixes.tsv'):
    for l in open(J+'/text/fixes.tsv',encoding='utf-8'):
        if l.strip() and l[0]!='#': a,b=l.rstrip('\n').split('\t'); fx[a]=b
ja={};used=set()
for u in us:
    t=T.get(u['n'])
    for i in u['ids']:
        l=i.split('|',1)[1]; v=fx.get(l,fx.get(str(u['n']),t))
        used|={l,str(u['n'])}
        if v is not None: ja[i]=clean(v)
for r in C.src:
    e=C.en(r); i=r['f']+'|'+r['l']; l=r['l']
    if 'CHARMAP_KEYID' in l and i not in ja:
        m=re.match(r'(Numpad|Mouse) (\d)$',e); v=KEY.get(e) or (m and {'Numpad':'テンキー','Mouse':'マウス'}[m[1]]+m[2])
        if v: ja[i]=v
    if r['f']=='Credits' and e in CR: ja[i]=CR[e]
    if l in fx and i not in ja: ja[i]=clean(fx[l]); used.add(l)
    if i in ja:
        s=r['en'].rstrip('\0'); ja[i]=unesc(ja[i])
        if s[:1]==' ' and not ja[i].startswith(' '): ja[i]=' '+ja[i]
rp=[l.rstrip('\n').split('\t') for l in open(J+'/text/replace.tsv',encoding='utf-8') if l.strip() and l[0]!='#']
for a,b in rp:
    n=0
    for i in ja:
        if a in ja[i]: ja[i]=ja[i].replace(a,b); n+=1
    if not n: print('置換が当たらない',a)
if 1:   # 対訳チェックの直し（番号<TAB>理由<TAB>訳）。fixes.tsv が優先
    N={str(u['n']):u for u in us}
    for f in sorted(glob.glob(J+'/text/rev_*.tsv')):
        for l in open(f,encoding='utf-8-sig'):
            p=l.rstrip('\r\n').split('\t')
            if len(p)!=3: print('形が違う',f,l[:60]); continue
            for i in N[p[0]]['ids']:
                k=i.split('|',1)[1]
                if k in fx or p[0] in fx: continue
                v=unesc(clean(p[2])); s0=[r for r in C.src if r['f']+'|'+r['l']==i][0]['en']
                ja[i]=(' ' if s0[:1]==' ' and v[:1]!=' ' else '')+v
for i in ja: ja[i]=re.sub(r'(?<=[\ue000-\uf8ff])\u3000',' ',ja[i]).replace('ズームイン/アウト','ズーム').replace('？未保存','？\n未保存')
with open(J+'/text/review.tsv','w',encoding='utf-8') as g:
    for u in us: i=u['ids'][0]; g.write('%d\t%s\t%s\t%s\n'%(u['n'],i,C.esc(u['en']),C.esc(ja.get(i,''))))
print('訳',len(ja),'未訳',[u['n'] for u in us if u['ids'][0] not in ja],'使われない直し',[k for k in fx if k not in used])
json.dump(ja,open(J+'/text/ja.json','w',encoding='utf-8'),ensure_ascii=False,indent=0)
