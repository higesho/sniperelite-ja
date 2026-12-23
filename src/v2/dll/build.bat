@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul
cd /d "%~dp0"
set O=..\build\release
set OUT=..\build\winmm.dll
set DEF=
if "%1"=="test" (
  set O=..\build\test
  set OUT=..\build\test\winmm.dll
  set DEF=/DSEJP_TEST
)
if not exist ..\build mkdir ..\build
if not exist %O% mkdir %O%
set MH=minhook\src\buffer.c minhook\src\hook.c minhook\src\trampoline.c minhook\src\hde\hde32.c
if exist sejp.rc (rc /nologo /fo %O%\sejp.res sejp.rc || exit /b 1) else (echo. > nul)
set RES=
if exist %O%\sejp.res set RES=%O%\sejp.res
cl /nologo /O2 /MT /W3 /utf-8 /LD /D_CRT_SECURE_NO_WARNINGS %DEF% /Fo%O%\ proxy.c sejp.c text.c linebreak.c subopt.c test.c %MH% %RES% /Fe%OUT% /link /DEF:winmm.def kernel32.lib user32.lib gdi32.lib dxguid.lib advapi32.lib shell32.lib dinput8.lib d3d11.lib dxgi.lib || exit /b 1
