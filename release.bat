@echo off
setlocal
cd /d "%~dp0"

echo ============================================================
echo  KDS Fan Launcher - release build + portable package
echo ============================================================
echo.

set "BL=%TEMP%\kds_release_build.log"
echo --- 1/4 Build (build.bat: MSVC /std:c++17 /O2 /MT, static CRT) ---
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
echo --- 2/4 Package dist\KDSFanLauncher-portable.zip ---
powershell -NoProfile -ExecutionPolicy Bypass -Command "$proj = '%~dp0'; $dist = Join-Path $proj 'dist'; New-Item -ItemType Directory -Force -Path $dist | Out-Null; $zip = Join-Path $dist 'KDSFanLauncher-portable.zip'; if (Test-Path $zip) { Remove-Item $zip -Force }; Compress-Archive -Path (Join-Path $proj 'KDSFanLauncher.exe'), (Join-Path $proj 'README.md'), (Join-Path $proj 'house-512.png') -DestinationPath $zip; $z = Get-Item $zip; Write-Host ('ZIP: ' + $z.FullName); Write-Host ('ZIP size: ' + [math]::Round($z.Length/1KB,1) + ' KB')"
if errorlevel 1 (
    echo [ERROR] Packaging failed.
    del "%BL%" 2>nul
    exit /b 1
)

echo.
echo --- 3/4 Installer (NSIS, optional) ---
set "HASNSIS="
where makensis >nul 2>nul && set "HASNSIS=1"
if defined HASNSIS (
    if not exist "payload" mkdir "payload"
    copy /y "KDSFanLauncher.exe" "payload\" >nul
    copy /y "README.md" "payload\" >nul
    copy /y "house-512.png" "payload\" >nul
    copy /y "LICENSE" "payload\" >nul
    copy /y "app.ico" "payload\" >nul
    makensis installer.nsi
    if errorlevel 1 (
        echo [ERROR] NSIS build failed.
        del "%BL%" 2>nul
        exit /b 1
    )
    if not exist "dist\KDSFanLauncher-Setup.exe" (
        echo [ERROR] dist\KDSFanLauncher-Setup.exe not created.
        del "%BL%" 2>nul
        exit /b 1
    )
    echo OK: dist\KDSFanLauncher-Setup.exe
) else (
    echo [SKIP] makensis not found - install NSIS 3:  winget install NSIS.NSIS
    echo        then run:  makensis installer.nsi
)

echo.
echo --- 4/4 Contents of dist\ ---
powershell -NoProfile -ExecutionPolicy Bypass -Command "$d = '%~dp0dist'; Get-ChildItem $d -File | ForEach-Object { '{0,-40} {1,12} B' -f $_.Name, $_.Length }"

echo.
echo --- Sizes ---
for %%F in ("KDSFanLauncher.exe" "dist\KDSFanLauncher-portable.zip") do echo   %%~fF : %%~zF bytes

echo.
echo [DONE] Release ready: dist\KDSFanLauncher-portable.zip + dist\KDSFanLauncher-Setup.exe (if NSIS installed)
del "%BL%" 2>nul
endlocal