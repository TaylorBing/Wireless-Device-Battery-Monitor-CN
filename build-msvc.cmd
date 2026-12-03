@echo off
setlocal
rem Run in a VS x64 Native Tools prompt, or pass the full path to vcvars64.bat.
if not "%~1"=="" (
    call "%~1"
    if errorlevel 1 exit /b 1
)
where cl >nul 2>&1
if errorlevel 1 (
    echo Run in an x64 Native Tools Command Prompt for Visual Studio, or pass vcvars64.bat as argument 1.
    exit /b 1
)
where rc >nul 2>&1
if errorlevel 1 (
    echo Windows SDK resource compiler rc.exe is required.
    exit /b 1
)
cd /d "%~dp0"
python scripts\pack-languages.py build-msvc\languages.txt
if errorlevel 1 exit /b 1
rc /nologo /I res /I build-msvc /fo build-msvc\app.res res\app.rc
if errorlevel 1 exit /b 1
cl /nologo /MP4 /std:c++17 /EHsc /utf-8 /O1 /MT /DNOMINMAX /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00 /Fobuild-msvc\ /Febuild-msvc\WirelessBattery.exe src\*.cpp src\drivers\*.cpp build-msvc\app.res /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF hid.lib setupapi.lib cfgmgr32.lib ole32.lib oleaut32.lib comctl32.lib gdi32.lib runtimeobject.lib ws2_32.lib winhttp.lib version.lib user32.lib shell32.lib advapi32.lib uuid.lib windowsapp.lib comdlg32.lib
exit /b %errorlevel%
