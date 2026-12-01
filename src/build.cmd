@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
cd /d "%~dp0" || exit /b 1
if not exist build mkdir build
cl /nologo /O2 /GS- /GR- /Oi /Zl /W4 /LD skipintro.cpp /Fo:build\skipintro.obj /link /NODEFAULTLIB /ENTRY:DllMain /OUT:build\SaboteurSkipIntro.asi /IMPLIB:build\SaboteurSkipIntro.lib kernel32.lib advapi32.lib user32.lib
exit /b %errorlevel%
