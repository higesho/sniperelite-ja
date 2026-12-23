import json,re,os,glob
J=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
src=json.load(open(J+'/text/src.json',encoding='utf-8'))
def en(r): return r['en'].rstrip('\0').strip(' ')
def esc(s): return ''.join('<%x>'%ord(c) if 0xe000<=ord(c)<0xf900 else c for c in s).replace('\n','\\n').replace('\t',' ')
def skip(r):
    l,e=r['l'],en(r)
    if r['f']=='Credits' or 'JAPANESE_CHARACTERS' in l or l.startswith('OSK_') or 'BUTTONICON' in l: return 1
    if re.search(r'NOTUSED|NOT REQUIRED|not used',e) or l in('SNIPER2_DEBUG_PLAYERNAME','SNIPER2_DEBUG_POLISH','SNIPER2_DEBUG_SINGLEBYTE','SNIPER2_PC_CHARACTERS','DEBUG_SPECIALCHARACTERS','SNIPER2_GAME_TITLE','M00_OBJ_0'): return 1
    if 'CHARMAP_KEYID' in l and not re.search('HOLD|PRESS$',l): return 1
    return not re.search('[A-Za-z]{2}',re.sub(r'%[-0-9.]*[a-z]','',e))
def norm(l): return re.sub(r'(_ALT|_2D|_3D)$','',l)
def group(r):
    f,l=r['f'],r['l']
    if f=='Cutscene' or re.match(r'FREE_LEVEL_BRIEF_M\d',l): return 'a_story'
    if f=='Objectives': return 'b_obj'
    if f=='DLC' or l.startswith('SNIPER2_MISSION_'): return 'c_dlc'
    if re.match('LOADING_HINT|SNIPER2_TUT|SNIPER2_PROMPT|SNIPER2_CODECON|SNIPER2_DEMO_TUT|DEMO_|LAYOUT|SNIPER2_CONTROL',l) or f in('Platform','Network','ToolText'): return 'd_play'
    if l.startswith('SNIPER_STATS'): return 'f_stats'
    return 'e_menu'
def build():
    units={}
    for r in src:
        if skip(r): continue
        e=en(r); k=(e.casefold() if len(e)>=15 else e.casefold()+'|'+norm(r['l']))
        u=units.setdefault(k,dict(en=e,ids=[],g=group(r))); u['ids'].append(r['f']+'|'+r['l'])
    us=sorted(units.values(),key=lambda u:u['g'])
    for i,u in enumerate(us): u['n']=i+1
    return us
if __name__=='__main__':
    us=build(); json.dump(us,open(J+'/text/units.json','w',encoding='utf-8'),ensure_ascii=False,indent=0)
    os.makedirs(J+'/text/chunks',exist_ok=True); os.makedirs(J+'/text/out',exist_ok=True)
    c=[];n=0;g=None;k=0
    def fl():
        global k,c,n
        if c:
            k+=1; open(J+'/text/chunks/c%02d_%s.txt'%(k,g),'w',encoding='utf-8').write('\n'.join(c)+'\n'); print(k,g,len(c),n)
        c=[];n=0
    for u in us:
        if g!=u['g'] or n>5200 or len(c)>=130: fl(); g=u['g']
        s=u['ids'][0].split('|',1)[1]; c.append('%d\t%s\t%s'%(u['n'],s,esc(u['en']))); n+=len(u['en'])
    fl(); print(len(us))
