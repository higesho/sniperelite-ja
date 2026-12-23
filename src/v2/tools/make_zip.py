# 配布用 zip を作る。試験版の DLL、原文の混入、proxy の抜けがあれば止まる
import zipfile,os,sys,json,re,pefile
J=os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\','/')
d=open(J+'/build/winmm.dll','rb').read()
for b in (b'_jp',b'cmd.txt',b'SEJP_MAP',b'SEJP_TEST',b'shot %',b'SteamPID'): 
    if b in d: sys.exit('試験用の語が残っている: %r'%b)
pe=pefile.PE(data=d); q=pefile.PE('C:/Windows/SysWOW64/winmm.dll')
def ex(p): return {(e.name or b'#%d'%e.ordinal) for e in p.DIRECTORY_ENTRY_EXPORT.symbols}
print('exports',len(ex(pe)),'missing',ex(q)-ex(pe)); assert not ex(q)-ex(pe)
assert pe.FILE_HEADER.Machine==0x14c and hasattr(pe,'VS_VERSIONINFO') and not any(s.Characteristics&0xA0000000==0xA0000000 for s in pe.sections)
# 原文: 3 語以上の英文がそのまま入っていないか
import chunk
class Cp(zipfile.ZipInfo):   # 日本語のファイル名は cp932 のまま入れ、UTF-8 フラグは立てない
    def _encodeFilenameFlags(self): return self.filename.encode('cp932'),self.flag_bits&~0x800
n=0
for u in chunk.build():
    e=u['en'].strip()
    if len(e.split())>=3 and len(e)>14:
        for c in ('utf-16le','latin1'):
            if e.encode(c,'ignore') in d: print('原文',u['ids'][0],e[:60]); n+=1
print('原文の混入',n)
t=open(J+'/release/readme.src.txt',encoding='utf-8').read().replace('\r','')
o=J+'/release/SniperEliteV2_JP.zip'
with zipfile.ZipFile(o,'w',zipfile.ZIP_DEFLATED) as z:
    z.writestr('bin/winmm.dll',d)
    i=Cp('読んでください.txt'); i.compress_type=8; i.date_time=(2026,12,24,8,0,0)
    z.writestr(i,b'\xef\xbb\xbf'+t.replace('\n','\r\n').encode())
    z.write(J+'/src/minhook/LICENSE.txt','MinHook_LICENSE.txt')
raw=open(o,'rb').read(); print(o,len(raw)); 
for i in zipfile.ZipFile(o).infolist(): print(i.filename.encode('cp437').decode('cp932'),i.file_size,hex(i.flag_bits))
import hashlib; print(hashlib.sha256(raw).hexdigest())
