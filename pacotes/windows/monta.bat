@echo off
rem Compila o instalador. Uso: monta.bat <pasta de saida> [/DFOTOS]. Precisa das ferramentas do Visual Studio 2022.
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSW%" -latest -products * -property installationPath`) do set "VS=%%i"
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
rc /nologo /fo "%~1\instala.res" instala.rc || exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS %~2 /Fo"%~1\\" /Fe"%~1\instala.exe" instala.cpp "%~1\instala.res" /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:..\..\src\app.manifest || exit /b 1
