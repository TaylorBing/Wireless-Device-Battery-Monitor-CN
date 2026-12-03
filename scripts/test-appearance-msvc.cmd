@echo off
setlocal
rem Use the same x64 developer prompt as build-msvc.cmd.
if not "%~1"=="" (
    call "%~1"
    if errorlevel 1 exit /b 1
)
cd /d "%~dp0.."
if not exist build-msvc\appearance.obj (
    echo Run build-msvc.cmd first.
    exit /b 1
)
cl /nologo /std:c++17 /EHsc /utf-8 /O1 /MT /DNOMINMAX /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00 /Fobuild-msvc\appearance_test.obj /Febuild-msvc\appearance_test.exe tests\appearance_test.cpp build-msvc\appearance.obj build-msvc\brands.obj build-msvc\i18n.obj build-msvc\app.res /link advapi32.lib user32.lib shell32.lib ole32.lib
if errorlevel 1 exit /b 1
build-msvc\appearance_test.exe
exit /b %errorlevel%
