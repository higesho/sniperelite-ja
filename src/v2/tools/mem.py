# 試験中のゲームの exe の書き込み可能な領域を読む: mem.py save 名前 / mem.py diff a b c…(交互に 0/1 と変わる所)
import ctypes,sys,struct,os,pefile
from ctypes import wintypes as w
T=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))+'/test/'
k=ctypes.WinDLL('kernel32',use_last_error=True); ps=ctypes.WinDLL('psapi')
k.OpenProcess.restype=w.HANDLE; k.ReadProcessMemory.argtypes=[w.HANDLE,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p]
def opn(): return k.OpenProcess(0x410,False,int(open(T+'pid.txt').read()))
def base(h):
    a=(ctypes.c_void_p*4)(); n=w.DWORD(); ps.EnumProcessModulesEx.argtypes=[w.HANDLE,ctypes.c_void_p,w.DWORD,ctypes.c_void_p,w.DWORD]
    ps.EnumProcessModulesEx(h,a,ctypes.sizeof(a),ctypes.byref(n),3); return a[0]
def read(h,a,n):
    b=ctypes.create_string_buffer(n); g=ctypes.c_size_t(); k.ReadProcessMemory(h,a,b,n,ctypes.byref(g)); return b.raw[:g.value]
pe=pefile.PE(T+'../../bin/SniperEliteV2.exe',fast_load=True)
S=[(s.VirtualAddress,s.Misc_VirtualSize) for s in pe.sections if s.Characteristics&0x80000000]
if sys.argv[1]=='poke':   # poke 番地(exe の番号) 16進の値 : 試験中のプロセスだけに書く
    h=k.OpenProcess(0x438,False,int(open(T+'pid.txt').read())); v=bytes.fromhex(sys.argv[3]); a=base(h)+int(sys.argv[2],16)-0x400000
    k.WriteProcessMemory.argtypes=[w.HANDLE,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p]
    print(k.WriteProcessMemory(h,a,v,len(v),None))
elif sys.argv[1]=='save':
    h=opn(); b=base(h)
    open(T+'snap_'+sys.argv[2],'wb').write(b''.join(b''.join(read(h,b+a+o,min(4096,n-o)).ljust(min(4096,n-o),b'\0') for o in range(0,n,4096)) for a,n in S)); print(hex(b),[hex(a) for a,n in S])
else:
    d=[open(T+'snap_'+x,'rb').read() for x in sys.argv[2:]]
    o=0
    for a,n in S:
        for i in range(n):
            v=[x[o+i] for x in d]
            if v[0]!=v[1] and len(set(v[::2]))==1 and len(set(v[1::2]))==1 and set(v)<={0,1}: print(hex(0x400000+a+i),v)
        o+=n
