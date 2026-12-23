# 試験: python run.py start [引数…] / cmd "key return" "wait 500" … / shot 名前 / stop / log [n]
import sys,os,subprocess,time,shutil,struct,re
from PIL import Image
G=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); T=G+'/_jp/test/'
PIDF=T+'pid.txt'
def pid(): 
    try: return int(open(PIDF).read())
    except: return 0
def alive():
    p=pid()
    return p and str(p) in subprocess.run(['tasklist','/fi',f'PID eq {p}','/fi','IMAGENAME eq SniperEliteV2.exe','/nh'],capture_output=True,text=True,errors='replace').stdout
def cmd(ls):
    f=T+'cmd.tmp'
    for _ in range(60):
        if not os.path.exists(T+'cmd.txt'): break
        time.sleep(.1)
    open(f,'w').write('\n'.join(ls)); os.replace(f,T+'cmd.txt')
def shot(name,wait=6):
    if not alive(): sys.exit('ゲームが動いていない')
    raw=T+'1.raw'
    if os.path.exists(raw): os.remove(raw)
    cmd(['shot 1']); t=time.time()
    while not os.path.exists(raw):
        if time.time()-t>wait+34: print('no shot; alive',alive()); return
        time.sleep(.1)
    for _ in range(50):
        try: d=open(raw,'rb').read(); assert len(d)>=12+1280*720*4; break
        except Exception: time.sleep(.1)
    w,h,f=struct.unpack_from('<3I',d); 
    mode='BGRX' if f in(87,88,91) else 'RGBX'
    im=Image.frombuffer('RGBA',(w,h),d[12:12+w*h*4],'raw','BGRA' if f in(87,88,91) else 'RGBA',0,1).convert('RGB'); im.save(G+f'/_jp/capture/{name}.png'); print(name,w,h,f)
a=sys.argv[1]
if a=='start':
    if alive(): sys.exit('already running')
    if not os.environ.get('NOCOPY'): shutil.copy(G+'/_jp/build/test/winmm.dll',G+'/bin/winmm.dll')
    if os.path.exists(T+'log.txt'): os.remove(T+'log.txt')
    e=dict(os.environ,SteamAppId='63380',SteamGameId='63380')
    si=subprocess.STARTUPINFO(); si.dwFlags=1; si.wShowWindow=4
    p=subprocess.Popen([(G+'/bin/SniperEliteV2.exe').replace('/','\\'),'-winsize','1280','720','-mute','-noassert']+sys.argv[2:],cwd=G,env=e,startupinfo=si)
    open(PIDF,'w').write(str(p.pid)); time.sleep(4); print(p.pid,'poll',p.poll())
elif a=='cmd': cmd(sys.argv[2:])
elif a=='shot': shot(sys.argv[2])
elif a=='seq':   # 例: seq "key return" @1500 "key down" @800 : @ms は待って撮影。最後に m.png へ並べる
    n=0; buf=[]; names=[]
    if os.path.exists(G+'/_jp/capture/m.png'): os.remove(G+'/_jp/capture/m.png')
    for x in sys.argv[2:]:
        if x[0]=='@':
            if buf: cmd(buf); buf=[]
            time.sleep(int(x[1:])/1000); n+=1; shot('q%d'%n); names.append(n)
        else: buf.append(x)
    if buf: cmd(buf)
    c=1 if n==1 else 2; W,H=(1280,720) if n==1 else (800,450)
    o=Image.new('RGB',(W*c,H*((n+c-1)//c)))
    for i in range(n): o.paste(Image.open(G+f'/_jp/capture/q{i+1}.png').resize((W,H)),(i%c*W,i//c*H))
    o.save(G+'/_jp/capture/m.png')
elif a=='tour':  # tour 番号… : ミッション選択を全部開けて、各ミッションの説明・地図・開始直後を撮り t_番号.png に並べる
    me=[sys.executable,os.path.abspath(__file__)]
    for k in map(int,sys.argv[2:]):
        subprocess.run(me+['stop']); subprocess.run(me+['start','-novid']); time.sleep(11); cmd(['key escape','wait 7000','key return','wait 6500']); time.sleep(12)
        subprocess.run([sys.executable,G+'/_jp/tools/mem.py','poke','b57092','01'])
        D=['key down','wait 350']; shot('t'); im=Image.open(G+'/_jp/capture/t.png').crop((30,150,160,170)).convert('L')   # 「難易度」の見出しがあればシングルプレイの画面
        if im.getextrema()[1]<150: print(k,'シングルプレイの画面ではない'); subprocess.run(me+['stop']); continue
        cmd(D*2+['key return','wait 5000']+D*(k-1)+['key return','wait 4500','key return'])
        L=lambda: open(T+'log.txt',encoding='utf-8',errors='replace').read()
        for _ in range(120):
            if 'envs/' in L() and '.ts ' in L().split('envs/')[-1]: break
            time.sleep(.5)
        time.sleep(7); o=Image.new('RGB',(1920,720)); n=0
        def add():
            global n
            shot('t'); o.paste(Image.open(G+'/_jp/capture/t.png').resize((640,360),Image.LANCZOS),(n%3*640,n//3*360)); shutil.copy(G+'/_jp/capture/t.png',G+f'/_jp/capture/big/{k}_{n}.png'); n+=1
        add(); cmd(['key return']); time.sleep(3); add(); cmd(['key return']); time.sleep(3.5)
        for _ in range(11):   # 見出しが空になったら「ゲーム開始」に合っている
            cmd(['key down']); time.sleep(.7); shot('t'); im=Image.open(G+'/_jp/capture/t.png').crop((560,130,720,156)).convert('L')
            if sum(v<70 for v in im.getdata())<60: break
        cmd(['key return']); time.sleep(3)
        for _ in range(4): time.sleep(1.8); add()
        o.save(G+f'/_jp/capture/t_{k}.png'); subprocess.run(me+['stop'])
elif a=='log': print(''.join(open(T+'log.txt',encoding='utf-8',errors='replace').readlines()[-int(sys.argv[2]) if len(sys.argv)>2 else 0:]))
elif a=='alive': print(alive())
elif a=='stop':
    if alive(): subprocess.run(['taskkill','/f','/pid',str(pid())],capture_output=True)
    time.sleep(1); f=G+'/bin/winmm.dll'
    if os.path.exists(f): os.remove(f)
    print('stopped',os.path.exists(f))
