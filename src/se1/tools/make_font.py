"""BIZ UDPゴシック Bold（OFL）→ build/SniperElite_JP/ font.bin・sejp_*.dds・subfont.ttf
 font.bin: 'SEJF', ページ数, ページ{名 0x6c, u16 先頭, u16 末尾, u32 幅, u32 高さ, {f32 u, v, 幅}…}  （ゲームのフォントの表と同じ並び）
 1 ページ = 連続した文字範囲 1 つ = 画像 1 枚。使わない字は幅 0"""
import os,struct,json,glob
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from fontTools import subset
from fontTools.ttLib import TTFont
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(R); O='build/SniperElite_JP/'; os.makedirs(O,exist_ok=True)
F='font/BIZUDPGothic-Bold.ttf'; SZ=38; LH=50; CW=42; f=ImageFont.truetype(F,SZ); cm=TTFont(F).getBestCmap()
ch=json.load(open('work/chars.json',encoding='utf-8')); game=set(ch['game'])
j1={bytes([a,b]).decode('euc_jp') for a in range(0xb0,0xd0) for b in range(0xa1,0xff) if not(a==0xcf and b>0xd3)}
base={chr(c) for c in range(0x3041,0x30ff)}|set('、。「」『』【】〈〉《》〔〕・ー々〇　〜！？：；，．（）％＆＋－／＝［］｛｝＜＞＃＊＠＿～￥…')
orig=set(range(0x20,0x100))|{0x152,0x153,0x178,0x20ac,0x2122}|set(range(0x2013,0x2027))
want={c for c in base|j1 if ord(c) in cm}|{c for c in game if ord(c) not in orig and not 0xe000<=ord(c)<=0xf8ff}
bad=[c for c in want if ord(c) not in cm and c!='\n']; print('フォントに無い字',bad); want={ord(c) for c in want if ord(c) in cm}
t,b=f.getbbox('国',anchor='ls')[1::2]; BASE=round(25.5-(t+b)/2)          # 国 の真ん中を大文字の真ん中（25.5）に
ws=sorted(want); runs=[]
for a,z in((0x2026,0x2026),(0x3000,0x30ff),(0xff01,0xff5e),(0x4e00,0x9fff)):
    l=[c for c in ws if a<=c<=z]; ws=[c for c in ws if not a<=c<=z]
    n=456
    runs+=[l[i:i+n] for i in range(0,len(l),n)]
while ws:                                                                     # 残りの記号: 近いものを 1 枚に
    l=[c for c in ws if c<ws[0]+0x80]; ws=ws[len(l):]; runs.append(l)
for p in glob.glob(O+'sejp_*.dds'): os.remove(p)
out=b''
for k,l in enumerate(runs):
    cap=[(w,h) for w,h in((64,64),(128,64),(128,128),(256,128),(256,256),(512,256),(512,512),(1024,512),(1024,1024)) if ((w-1)//CW)*((h-1)//(LH+2))>=len(l)][0]
    W,H=cap; im=Image.new('L',cap,0); d=ImageDraw.Draw(im); g={}; nc=(W-1)//CW
    for i,c in enumerate(l):
        x,y=2+i%nc*CW,1+i//nc*(LH+2); s=chr(c); adv=min(f.getlength(s),CW-2); x0,y0,x1,y1=f.getbbox(s,anchor='ls')
        if s=='　': adv=SZ
        if s!='　':
            assert y+BASE+y0>=y-1 and y+BASE+y1<=y+LH+1,(s,y0,y1); d.text((x,y+BASE),s,font=f,fill=255,anchor='ls')
            if x1>adv+1 or x0<-1: print('横にはみ出す',s,x0,x1,adv)
        g[c]=(x/W,y/H,float(round(adv+.5)))
    a=np.array(im); q=((a.astype(int)+8)//17).astype(np.uint64); B=q.reshape(H//4,4,W//4,4).transpose(0,2,1,3).reshape(-1,16)
    v=np.zeros(len(B),np.uint64)
    for i in range(16): v|=B[:,i]<<np.uint64(4*i)
    data=np.zeros((len(B),2),'<u8'); data[:,0]=v; data[:,1]=0xffffffff
    hd=b'DDS '+struct.pack('<7I',124,0x1007|0x80000,H,W,W*H,0,0)+b'\0'*44+struct.pack('<2I4s5I',32,4,b'DXT3',0,0,0,0,0)+struct.pack('<5I',0x1000,0,0,0,0)
    assert len(hd)==128; open(O+'sejp_%d.dds'%k,'wb').write(hd+data.tobytes())
    if k in(1,3): im.save('capture/font%d.png'%k)
    nm=b'\\fonts\\sejp_%d.tga'%k
    out+=nm+b'\0'*(0x6c-len(nm))+struct.pack('<HHII',l[0],l[-1],W,H)+b''.join(struct.pack('<3f',*g.get(c,(0,0,0))) for c in range(l[0],l[-1]+1))
    print(k,hex(l[0]),hex(l[-1]),len(l),cap)
open(O+'font.bin','wb').write(b'SEJF'+struct.pack('<I',len(runs))+out)
# 動画の字幕用
op=subset.Options(); op.name_IDs=[0,13,14]; op.notdef_outline=True; T=TTFont(F); s=subset.Subsetter(op); s.populate(unicodes=[ord(c) for c in set(ch['movie'])|base|{chr(i) for i in range(0x20,0x7f)}]); s.subset(T)
for i,v in((1,'SEJP Subtitle'),(2,'Bold'),(4,'SEJP Subtitle Bold'),(6,'SEJPSubtitle-Bold'),(3,'SEJPSubtitle-Bold')): T['name'].setName(v,i,3,1,0x409)
T.save(O+'subfont.ttf'); mm=[c for c in ch['movie'] if ord(c)>32 and ord(c) not in cm]; print('字幕に無い字',mm)
print(sum(os.path.getsize(p) for p in glob.glob(O+'*')))
