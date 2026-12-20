@echo off
setlocal
cd /d "%~dp0"

echo ============================================================
echo  KDS Fan Launcher - release build + portable package
echo ============================================================
echo.

set "BL=%TEMP%\kds_release_build.log"
echo --- 1/3 Build (build.bat: MSVC /std:c++17 /O2 /MT, static CRT) ---
call build.bat > "%BL%" 2>&1
set "BCE=%ERRORLEVEL%"
type "%BL%"
if not "%BCE%"=="0" (
    echo.
    echo [ERROR] Build failed - release aborted.
    del "%BL%" 2>nul
    exit /b 1
)
findstr /i /c:"BUILD FAILED" "%BL%" >nul
if not errorlevel 1 (
    echo.
    echo [ERROR] Build failed - release aborted.
    del "%BL%" 2>nul
    exit /b 1
)
findstr /i /c:"warning" "%BL%" >nul
if errorlevel 1 (
    echo Build OK: 0 warnings.
) else (
    echo [WARN] Compiler warnings detected in build log - review above.
    findstr /i /c:"warning" "%BL%"
)
if not exist "KDSFanLauncher.exe" (
    echo [ERROR] KDSFanLauncher.exe not found after build.
    del "%BL%" 2>nul
    exit /b 1
)

echo.
echo --- 2/3 Package dist\KDSFanLauncher-portable.zip ---
powershell -NoProfile -ExecutionPolicy Bypass -Command "$proj = '%~dp0'; $dist = Join-Path $proj 'dist'; New-Item -ItemType Directory -Force -Path $dist | Out-Null; $zip = Join-Path $dist 'KDSFanLauncher-portable.zip'; if (Test-Path $zip) { Remove-Item $zip -Force }; Compress-Archive -Path (Join-Path $proj 'KDSFanLauncher.exe'), (Join-Path $proj 'README.md'), (Join-Path $proj 'house-512.png') -DestinationPath $zip; $z = Get-Item $zip; Write-Host ('ZIP: ' + $z.FullName); Write-Host ('ZIP size: ' + [math]::Round($z.Length/1KB,1) + ' KB')"
if errorlevel 1 (
    echo [ERROR] Packaging failed.
    del "%BL%" 2>nul
    exit /b 1
)

echo.
echo --- 3/3 Contents of dist\KDSFanLauncher-portable.zip ---
powershell -NoProfile -ExecutionPolicy Bypass -Command "$zip = '%~dp0dist\KDSFanLauncher-portable.zip'; Add-Type -AssemblyName System.IO.Compression.FileSystem; $z = [IO.Compression.ZipFile]::OpenRead($zip); $z.Entries | ForEach-Object { '{0,-34} {1,10} B' -f $_.FullName, $_.Length }; $z.Dispose()"

echo.
echo --- Sizes ---
for %%F in ("KDSFanLauncher.exe" "dist\KDSFanLauncher-portable.zip") do echo   %%~fF : %%~zF bytes

echo.
echo [DONE] Release ready: dist\KDSFanLauncher-portable.zip
del "%BL%" 2>nul
endlocal