import sys,re,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
def rd(p): return [l.split('\t',1) for l in open(p,encoding='utf-8').read().split('\n') if l]
def chk(i,e,j):
    b=[]; tk=lambda s:sorted(re.findall('<[0-9a-f]{4}>',s)); f=lambda s:re.findall(r'%(?:ls|[.\d]*[sSduf%c])',s)
    if tk(e)!=tk(j): b.append('記号が違う %s -> %s'%(tk(e),tk(j)))
    if f(e)!=f(j): b.append('%%書式が違う %s -> %s'%(f(e),f(j)))
    if i[0]=='S' and e.count('\\n')!=j.count('\\n') and not e.endswith('\\n'): b.append('改行の数 %d -> %d'%(e.count('\\n'),j.count('\\n')))
    if not j.strip(): b.append('空')
    if not re.search('[\u3040-\u30ff\u4e00-\u9fff]',j) and len(re.sub('[^a-z]','',e))>4 and e!='Mono': b.append('日本語がない: '+j)
    if '\\\\n' in j or re.search('[\u0400-\u04ff\uac00-\ud7a3]',j): b.append('変な字')
    if re.search('<e[9b][0-9a-f]{2}>を',j): b.append('<e9xx>/<ebxx> の直後に「を」')
    if re.search('[a-z]{4,}',re.sub('<[0-9a-f]{4}>|%\w+|\\\\n','',j)) and i[0]!='E': b.append('英語が残る: '+j[:60])
    return b
if __name__=='__main__':
    n=sys.argv[1];s=rd(R+'/text/chunks/%s.tsv'%n);o=rd(R+'/text/out/%s.tsv'%n);d={x[0]:x[1] for x in o if len(x)==2};k=0
    for i,e in s:
        if i not in d: print(i,'抜け');k+=1;continue
        for m in chk(i,e,d[i]): print(i,m);k+=1
    print('行',len(s),'訳',len(d),'問題',k)
