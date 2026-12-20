@echo off
setlocal
set "VCVARS="
for /d %%D in ("C:\Program Files\Microsoft Visual Studio\2022\*" "C:\Program Files\Microsoft Visual Studio\18\*" "C:\Program Files\Microsoft Visual Studio\*") do if exist "%%~D\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%~D\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS echo ERROR: vcvars64.bat not found - install Visual Studio Build Tools C++ & exit /b 1
call "%VCVARS%" >nul
echo Compiling resources (embedded wrappers\ddraw.dll) ...
rc /nologo /fo kds.res kds.rc
if errorlevel 1 echo RC FAILED & exit /b 1
echo Compiling main.cpp -^> KDSFanLauncher.exe ...
cl /nologo /std:c++17 /EHsc /O2 /MT /utf-8 /DUNICODE /D_UNICODE main.cpp kds.res /Fe:KDSFanLauncher.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib ole32.lib uuid.lib
if errorlevel 1 echo BUILD FAILED & exit /b 1
if exist main.obj del main.obj
if exist kds.res del kds.res
echo.
echo OK: KDSFanLauncher.exe built. Copy it into your Neighbours from Hell folder or add the game folder in the launcher.
