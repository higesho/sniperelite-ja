# python tools/check.py [c01 …] : text/out/cNN.tsv を検査（番号<TAB>訳）
import json,re,os,sys,glob
J=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
from collections import Counter
chars=set(open(J+'/text/chars.txt',encoding='utf-8').read())
ICON=re.compile(r'<[0-9a-f]{4}>'); FMT=re.compile(r'%[-0-9.]*[a-zA-Z%]')
def chk(e,t):
    r=[]
    if not t.strip(): return ['空']
    if Counter(ICON.findall(e))!=Counter(ICON.findall(t)): r.append('アイコンの個数')
    if FMT.findall(re.sub(r'%( |$)','',e))!=FMT.findall(re.sub(r'%( |$)','',t)) and '% OFF' not in e: r.append('%書式')
    if e.count('\\n')!=t.count('\\n'): r.append('\\n の個数 %d→%d'%(e.count('\\n'),t.count('\\n')))
    if e.count('|')!=t.count('|'): r.append('| の個数')
    if e.startswith('}')!=t.startswith('}'): r.append('先頭の }')
    b=ICON.sub('',t).replace('\\n','')
    bad=[c for c in b if c not in chars and c not in ' \u3000']
    if bad: r.append('使えない字 '+''.join(sorted(set(bad))))
    if re.search(r'[ぁ-んァ-ヶ一-龥] [ぁ-んァ-ヶ一-龥]',b): r.append('日本語の間に空白')
    if not re.search(r'[ぁ-んァ-ヶ一-龥]',b) and re.search('[A-Za-z]{4}',b): r.append('英語のまま')
    if re.search(r'です|ます',t) and re.match(r'(M\d|FREE_LEVEL_BRIEF_M\d)',LAB): r.append('語りに です・ます')
    return r
LAB=''
if __name__=='__main__':
    a=sys.argv[1:]; ng=0
    for c in sorted(glob.glob(J+'/text/chunks/c*.txt')):
        k=os.path.basename(c)[:3]
        if a and k not in a: continue
        o=J+'/text/out/%s.tsv'%k
        if not os.path.exists(o): print(k,'まだ無い'); ng+=1; continue
        T={}
        for l in open(o,encoding='utf-8-sig'):
            p=l.rstrip('\r\n').split('\t')
            if len(p)>=2 and p[0].strip().isdigit(): T[int(p[0])]=p[-1]
        for l in open(c,encoding='utf-8'):
            n,LAB,e=l.rstrip('\n').split('\t'); n=int(n)
            if n not in T: print(k,n,'訳が無い'); ng+=1; continue
            for m in chk(e,T[n]): print(k,n,m,'|',e[:60],'|',T[n][:60]); ng+=1
    print('問題',ng)
