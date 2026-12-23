@echo off
rem Builds bin\IncreasedStashBagSize.asi for VISE.
rem Usage: build.bat [path\to\VISE\sdk\include]
rem Needs Visual Studio 2022 (or Build Tools) with "Desktop development with C++".
setlocal EnableExtensions
cd /d "%~dp0"

set "SDKINC=%~1"
if "%SDKINC%"=="" set "SDKINC=%~dp0..\VISE\sdk\include"

if exist "%SDKINC%\vise.hpp" goto have_sdk
echo VISE SDK headers not found at "%SDKINC%", downloading VISE...
where git >nul 2>&1 || goto no_git
git clone --depth 1 https://github.com/letilav0/VISE "%~dp0..\VISE"
set "SDKINC=%~dp0..\VISE\sdk\include"
if not exist "%SDKINC%\vise.hpp" goto no_sdk
:have_sdk
echo VISE SDK: %SDKINC%

where cl >nul 2>&1 && goto have_cl
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto no_vs
"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\isb_vswhere.txt"
set "VSDIR="
set /p VSDIR=<"%TEMP%\isb_vswhere.txt"
del "%TEMP%\isb_vswhere.txt" 2>nul
if not defined VSDIR goto no_vs
set "VCVARS=%VSDIR%\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" goto no_vs
call "%VCVARS%" >nul
where cl >nul 2>&1 || goto no_vs
:have_cl

if not exist build mkdir build
if not exist bin mkdir bin
echo Building bin\IncreasedStashBagSize.asi ...
cl /nologo /std:c++20 /O2 /MT /LD /utf-8 /W3 /permissive- /I"%SDKINC%" /Fo:build\IncreasedStashBagSize.obj src\plugin.cpp /link /NOLOGO /OUT:bin\IncreasedStashBagSize.asi /IMPLIB:build\IncreasedStashBagSize.lib
if errorlevel 1 goto fail
echo.
echo OK: %~dp0bin\IncreasedStashBagSize.asi
goto done

:no_git
echo git not found. Install git or download VISE manually and run:
echo     build.bat C:\path\to\VISE\sdk\include
goto fail
:no_sdk
echo Download of VISE failed.
goto fail
:no_vs
echo Visual Studio C++ compiler not found.
echo Install Visual Studio 2022 or "Build Tools for Visual Studio 2022"
echo with the "Desktop development with C++" workload.
:fail
set "FAILED=1"
echo.
echo BUILD FAILED.
:done
if not defined NO_PAUSE pause
if defined FAILED exit /b 1
exit /b 0
