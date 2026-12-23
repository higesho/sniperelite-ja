"""text/out/*.tsv + text/staff.tsv + text/fixes.tsv → build/SniperElite_JP/text.tsv（ID, 原文の照合番号, 訳）
 原文は配布物に入れない。照合番号は UTF-16 の FNV1a"""
import json,re,os,glob,sys
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R)
A=json.load(open('work/all.json',encoding='utf-8')); F={'E':'English','P':'PC_Text_Eng','R':'RadioEng','S':'SM_Eng','K':'SSpk_Eng'}
def fnv(s):
    h=2166136261
    for b in s.encode('utf-16le'): h=(h^b)*16777619&0xffffffff
    return h
def enc(s): return re.sub('<(e[0-9a-f]{3})>',lambda m:chr(int(m[1],16)),s)
def rd(p): return [l.split('\t',1) for l in open(p,encoding='utf-8-sig').read().split('\n') if '\t' in l and l[0]!='#']
def unify(k,j):
    for a,b in(('狙撃兵','狙撃手'),('操縦士','パイロット'),('支援班','支援部隊')): j=j.replace(a,b)
    j=re.sub(r'([！？]) +(?=[^ -~])',r'\1',j)
    j=re.sub(r':(?=\\n)','：',j)
    if k[0]=='S': j=j.replace('ロシア軍','ソ連軍')
    return j
def load():
    t={}
    for p in sorted(glob.glob('text/out/c*.tsv')): t.update(rd(p))
    names={i:j for i,j in rd('text/staff.tsv')}
    for i in range(1545,1651):
        e=A['English'][i][3].strip()
        if e in names: t['E:%d'%i]=names[e]
    for p in sorted(glob.glob('text/rev/c*.tsv')):      # 対訳チェックの直し
        for l in open(p,encoding='utf-8-sig').read().split('\n'):
            q=l.split('\t')
            if len(q)>=2 and q[0] in t: t[q[0]]=q[1]
    for k in t: t[k]=unify(k,t[k])
    for p in('text/fixes.tsv',):
        if os.path.exists(p): t.update(rd(p))
    return t
def post(k,e,j):
    j=enc(j); e2=e.replace('\n','\\n')
    a=re.match(r'(?: |\\n)*',e2)[0]; b=re.search(r'(?: |\\n)*$',e2)[0]
    j=re.sub(r'^(?: |\\n)*','',j); j=re.sub(r'(?: |\\n)*$','',j); return a+j+b
if __name__=='__main__':
    T=load(); o=[]; U=set(); miss=[]
    for k,f in F.items():
        for t,i,h,e in A[f]:
            q='%s:%d'%(k,i); j=T.get(q)
            if j is None:
                if re.search('[A-Za-z]{2}',e): miss.append(q)
                continue
            j=post(k,e,j)
            if j==e.replace('\n','\\n'): continue
            o.append('%s\t%08x\t%s'%(q,fnv(e),j)); U|=set(j)
    os.makedirs('build/SniperElite_JP',exist_ok=True); open('build/SniperElite_JP/text.tsv','w',encoding='utf-8',newline='\n').write('# Sniper Elite 日本語化パッチの訳文。3 列目を書き換えると、次の起動から反映される（番号と照合番号は変えない）\n'+'\n'.join(o)+'\n')
    m=open('text/movies.tsv',encoding='utf-8').read(); open('build/SniperElite_JP/movies.tsv','w',encoding='utf-8',newline='\n').write(m)
    json.dump({'game':''.join(sorted(U)),'movie':''.join(sorted(set(m)))},open('work/chars.json','w',encoding='utf-8'),ensure_ascii=False)
    print('訳',len(o),'訳なし(英字あり)',len(miss),miss[:200])
