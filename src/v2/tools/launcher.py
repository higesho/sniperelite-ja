# ランチャーを見えないデスクトップで起動し、読み込んだ DLL の一覧と画面を取る
import ctypes,subprocess,time,sys,os
from ctypes import wintypes as w
from PIL import Image
G=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
u=ctypes.WinDLL('user32',use_last_error=True);k=ctypes.WinDLL('kernel32',use_last_error=True);g=ctypes.WinDLL('gdi32')
u.CreateDesktopW.restype=w.HANDLE; u.CreateDesktopW.argtypes=[w.LPCWSTR,ctypes.c_void_p,ctypes.c_void_p,w.DWORD,w.DWORD,ctypes.c_void_p]
u.SetThreadDesktop.argtypes=[w.HANDLE]
d=u.CreateDesktopW('sejp_l',None,None,0,0x10000000,None); print('desk',bool(d),u.SetThreadDesktop(d))
class SI(ctypes.Structure): _fields_=[('cb',w.DWORD),('r',w.LPWSTR),('desk',w.LPWSTR),('t',w.LPWSTR)]+[(f'a{i}',w.DWORD) for i in range(8)]+[('sw',w.WORD),('c2',w.WORD),('l',ctypes.c_void_p),('i',w.HANDLE),('o',w.HANDLE),('e',w.HANDLE)]
class PI(ctypes.Structure): _fields_=[('p',w.HANDLE),('t',w.HANDLE),('pid',w.DWORD),('tid',w.DWORD)]
si=SI(); si.cb=ctypes.sizeof(si); si.desk='sejp_l'; pi=PI()
exe=(G+'\\Launcher\\SniperV2Launcher.exe').replace('/','\\')
print(k.CreateProcessW(exe,ctypes.create_unicode_buffer('"%s"'%exe),None,None,False,0,None,G,ctypes.byref(si),ctypes.byref(pi)),pi.pid)
time.sleep(float(sys.argv[1]) if len(sys.argv)>1 else 6)
ps=ctypes.WinDLL('psapi'); a=(ctypes.c_void_p*512)(); n=w.DWORD(); ps.EnumProcessModulesEx.argtypes=[w.HANDLE,ctypes.c_void_p,w.DWORD,ctypes.c_void_p,w.DWORD]
ps.EnumProcessModulesEx(pi.p,a,ctypes.sizeof(a),ctypes.byref(n),3); ms=[]
ps.GetModuleFileNameExW.argtypes=[w.HANDLE,ctypes.c_void_p,w.LPWSTR,w.DWORD]
for i in range(n.value//ctypes.sizeof(ctypes.c_void_p)):
    b=ctypes.create_unicode_buffer(400); ps.GetModuleFileNameExW(pi.p,a[i],b,400); ms.append(b.value)
print('\n'.join(m if 'System32' not in m and 'SysWOW64' not in m and 'SysWow64' not in m else os.path.basename(m) for m in ms).replace('\n',' | '))
P=ctypes.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
u.EnumDesktopWindows.argtypes=[w.HANDLE,P,w.LPARAM]
c=[0]
def cb(h,_):
    p=w.DWORD(); u.GetWindowThreadProcessId(h,ctypes.byref(p)); r=w.RECT(); u.GetWindowRect(h,ctypes.byref(r)); t=ctypes.create_unicode_buffer(200); u.GetWindowTextW(h,t,200)
    W,H=r.right-r.left,r.bottom-r.top
    if p.value==pi.pid and u.IsWindowVisible(h) and W>50 and H>50:
        c[0]+=1; print('win',hex(h),repr(t.value),W,H)
        dc=u.GetDC(None); m=g.CreateCompatibleDC(dc); bm=g.CreateCompatibleBitmap(dc,W,H); g.SelectObject(m,bm); u.PrintWindow(h,m,2)
        bi=(ctypes.c_uint32*10)(40,W,(-H)&0xffffffff,1|32<<16); buf=ctypes.create_string_buffer(W*H*4); g.GetDIBits(m,bm,0,H,buf,bi,0)
        Image.frombuffer('RGB',(W,H),buf,'raw','BGRX',0,1).save(G+f'/_jp/capture/l{c[0]}.png')
    return True
for f in (u.GetDC,g.CreateCompatibleDC,g.CreateCompatibleBitmap,g.SelectObject): f.restype=ctypes.c_void_p
u.GetDC.argtypes=[w.HWND]; g.CreateCompatibleDC.argtypes=[ctypes.c_void_p]; g.CreateCompatibleBitmap.argtypes=[ctypes.c_void_p,ctypes.c_int,ctypes.c_int]; g.SelectObject.argtypes=[ctypes.c_void_p]*2; u.PrintWindow.argtypes=[w.HWND,ctypes.c_void_p,w.UINT]; g.GetDIBits.argtypes=[ctypes.c_void_p,ctypes.c_void_p,w.UINT,w.UINT,ctypes.c_void_p,ctypes.c_void_p,w.UINT]
u.EnumDesktopWindows(d,P(cb),0); k.TerminateProcess(pi.p,0)
