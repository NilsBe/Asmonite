@echo off
rem Translates every C example for Windows with cbelle.exe: each *.c of ..\examples\windows_intel (with -I lib) and of
rem ..\examples\common (with -I lib\windows -I lib, the network of the PC). The programs go into out\windows_intel and
rem out\common (or into out\arm64\... with "arm64": for Windows on ARM64, --target windows-arm64).
rem
rem   build_examples            for Windows (x86)
rem   build_examples arm64      for Windows on ARM64
rem
rem Exit code 0 when all translate, else 1 (each one that does not is listed). cbelle.exe is the one in this folder
rem (the repository) or the one next to Asmonite.exe (the ZIP of Asmonite: cBelle\ is beside it).
setlocal enabledelayedexpansion
cd /d "%~dp0"
set CBELLE=.\cbelle.exe
if not exist %CBELLE% set CBELLE=..\cbelle.exe
if not exist %CBELLE% (
    echo cbelle.exe is neither in %CD% nor next to it
    exit /b 1
)
set TARGET=
set OUT=out
if /i "%~1"=="arm64" (
    set TARGET=--target windows-arm64
    set OUT=out\arm64
)
set COUNT=0
set FAILED=0
call :folder windows_intel "-I lib"
call :folder common "-I lib\windows -I lib"
echo %COUNT% examples, %FAILED% failed; the programs are in %CD%\%OUT%
if %FAILED% neq 0 exit /b 1
exit /b 0

rem :folder <folder of ..\examples> <-I options>
:folder
if not exist "%OUT%\%~1" mkdir "%OUT%\%~1"
for %%f in (..\examples\%~1\*.c) do (
    set /a COUNT+=1
    %CBELLE% "%%f" "%OUT%\%~1\%%~nf.exe" %TARGET% %~2 > "%OUT%\msg.txt" 2>&1
    if errorlevel 1 (
        set /a FAILED+=1
        echo   %~1\%%~nxf does not translate:
        type "%OUT%\msg.txt"
    ) else (
        echo   %~1\%%~nxf -^> %OUT%\%~1\%%~nf.exe
    )
)
del "%OUT%\msg.txt" 2> nul
exit /b 0
