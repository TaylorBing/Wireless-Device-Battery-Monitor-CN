@echo off
setlocal
if not "%~1"=="" (
    call "%~1"
    if errorlevel 1 exit /b 1
)
cd /d "%~dp0.."
if not exist build-msvc mkdir build-msvc
cl /nologo /std:c++17 /EHsc /utf-8 /O1 /MT /DNOMINMAX /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00 /Fobuild-msvc\ /Febuild-msvc\mouse_wake_test.exe tests\mouse_wake_test.cpp src\drivers\kysona.cpp
if errorlevel 1 exit /b 1
build-msvc\mouse_wake_test.exe
exit /b %errorlevel%
