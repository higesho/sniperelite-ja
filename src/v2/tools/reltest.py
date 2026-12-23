# リリース版 DLL を入れたゲーム本体を見えないデスクトップで起動し、読み込んだ DLL の一覧と画面を取る
import ctypes,subprocess,time,sys,os
from ctypes import wintypes as w
from PIL import Image
G=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
u=ctypes.WinDLL('user32',use_last_error=True);k=ctypes.WinDLL('kernel32',use_last_error=True);g=ctypes.WinDLL('gdi32')
u.CreateDesktopW.restype=w.HANDLE; u.CreateDesktopW.argtypes=[w.LPCWSTR,ctypes.c_void_p,ctypes.c_void_p,w.DWORD,w.DWORD,ctypes.c_void_p]
u.SetThreadDesktop.argtypes=[w.HANDLE]
d=u.CreateDesktopW('sejp_r',None,None,0,0x10000000,None); print('desk',bool(d),u.SetThreadDesktop(d))
class SI(ctypes.Structure): _fields_=[('cb',w.DWORD),('r',w.LPWSTR),('desk',w.LPWSTR),('t',w.LPWSTR)]+[(f'a{i}',w.DWORD) for i in range(8)]+[('sw',w.WORD),('c2',w.WORD),('l',ctypes.c_void_p),('i',w.HANDLE),('o',w.HANDLE),('e',w.HANDLE)]
class PI(ctypes.Structure): _fields_=[('p',w.HANDLE),('t',w.HANDLE),('pid',w.DWORD),('tid',w.DWORD)]
os.environ['SteamAppId']=os.environ['SteamGameId']='63380'; si=SI(); si.cb=ctypes.sizeof(si); si.desk='sejp_r'; pi=PI()
exe=(G+'\\bin\\SniperEliteV2.exe').replace('/','\\')
print(k.CreateProcessW(exe,ctypes.create_unicode_buffer('"%s" -winsize 1280 720 -mute -noassert -novid'%exe),None,None,False,0,None,G,ctypes.byref(si),ctypes.byref(pi)),pi.pid)
time.sleep(float(sys.argv[1]) if len(sys.argv)>1 else 6)
ec=w.DWORD(); k.GetExitCodeProcess(pi.p,ctypes.byref(ec)); print('exit',hex(ec.value)); ps=ctypes.WinDLL('psapi'); a=(ctypes.c_void_p*512)(); n=w.DWORD(); ps.EnumProcessModulesEx.argtypes=[w.HANDLE,ctypes.c_void_p,w.DWORD,ctypes.c_void_p,w.DWORD]
ps.EnumProcessModulesEx(pi.p,a,ctypes.sizeof(a),ctypes.byref(n),3); ms=[]
ps.GetModuleFileNameExW.argtypes=[w.HANDLE,ctypes.c_void_p,w.LPWSTR,w.DWORD]
for i in range(n.value//ctypes.sizeof(ctypes.c_void_p)):
    b=ctypes.create_unicode_buffer(400); ps.GetModuleFileNameExW(pi.p,a[i],b,400); ms.append(b.value)
print('\n'.join(m if 'System32' not in m and 'SysWOW64' not in m and 'SysWow64' not in m else os.path.basename(m) for m in ms).replace('\n',' | '))
# メモリに訳文が載っているか(DLL 自身の中は数えない)
class MBI(ctypes.Structure): _fields_=[('b',ctypes.c_void_p),('ab',ctypes.c_void_p),('ap',w.DWORD),('pad',w.DWORD),('n',ctypes.c_size_t),('st',w.DWORD),('pr',w.DWORD),('ty',w.DWORD)]
k.VirtualQueryEx.argtypes=[w.HANDLE,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t]; k.ReadProcessMemory.argtypes=[w.HANDLE,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p]
a=0; m=MBI(); W=['シングルプレイ','ブランデンブルク門','ミッション失敗','SINGLE PLAYER','Mission Failed']; c=dict.fromkeys(W,0)
while a<0xffff0000 and k.VirtualQueryEx(pi.p,a,ctypes.byref(m),ctypes.sizeof(m)):
    if m.st==0x1000 and m.ty==0x20000 and not m.pr&0x101:
        b=ctypes.create_string_buffer(m.n); k.ReadProcessMemory(pi.p,a,b,m.n,None)
        for x in W: c[x]+=b.raw.count(x.encode('utf-16le'))
    a=(m.b or 0)+m.n
print(c); k.GetExitCodeProcess(pi.p,ctypes.byref(ec)); print('exit',hex(ec.value)); k.TerminateProcess(pi.p,0)
