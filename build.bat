@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual C++ bulunamadi & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
rc /nologo /fo kirbac.res kirbac.rc || exit /b 1
cl /nologo /utf-8 /W3 /O1 /Oi /GS- yampiri.c kirbac.res /Fe:Yampiri.exe /link /NODEFAULTLIB /ENTRY:start /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib uuid.lib
set ERR=%ERRORLEVEL%
del yampiri.obj kirbac.res 2>nul
exit /b %ERR%
