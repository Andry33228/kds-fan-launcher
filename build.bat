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
if exist KDSFanLauncher.exe del KDSFanLauncher.exe >nul 2>&1
cl /nologo /std:c++17 /EHsc /O2 /MT /utf-8 /DUNICODE /D_UNICODE main.cpp catalog.cpp kds.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib ole32.lib uuid.lib winhttp.lib bcrypt.lib
if errorlevel 1 echo BUILD FAILED & exit /b 1
if not exist main.exe echo BUILD FAILED: main.exe missing & exit /b 1
move /y main.exe KDSFanLauncher.exe >nul
if exist main.obj del main.obj
if exist catalog.obj del catalog.obj
if exist kds.res del kds.res
echo.
echo OK: KDSFanLauncher.exe built. Copy it into your Neighbours from Hell folder or add the game folder in the launcher.
