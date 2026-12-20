; ============================================================
;  KDS Fan Launcher — установщик NSIS 3 (Unicode, MUI2, русский)
;  Сборка: makensis installer.nsi
;  Нужен NSIS 3: winget install NSIS.NSIS
;
;  Папка payload\ (готовится release.bat) должна содержать:
;    KDSFanLauncher.exe, README.md, house-512.png, LICENSE, app.ico
;  Пользовательские файлы (launcher.ini, speedrun-pb.ini, backups\, логи)
;  при обновлении НЕ перезаписываются и при удалении спрашивают отдельно.
; ============================================================
Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "FileFunc.nsh"

!define APP_NAME "KDS Fan Launcher"
!define APP_EXE "KDSFanLauncher.exe"
!define APP_VER "1.0.0"
!define PUBLISHER "Andry33228"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\KDS Fan Launcher"

Name "${APP_NAME}"
OutFile "dist\KDSFanLauncher-Setup.exe"
InstallDir "$LOCALAPPDATA\KDS Fan Launcher"
InstallDirRegKey HKCU "${UNINST_KEY}" "InstallDir"
RequestExecutionLevel user
ShowInstDetails show
ShowUninstDetails show
BrandingText "${APP_NAME} ${APP_VER}"

VIProductVersion "1.0.0.0"
VIAddVersionKey /LANG=1049 "ProductName" "${APP_NAME}"
VIAddVersionKey /LANG=1049 "ProductVersion" "${APP_VER}"
VIAddVersionKey /LANG=1049 "CompanyName" "${PUBLISHER}"
VIAddVersionKey /LANG=1049 "FileDescription" "Установщик ${APP_NAME}"

!define MUI_ABORTWARNING
!define MUI_ICON "app.ico"
!define MUI_UNICON "app.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP_EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Запустить ${APP_NAME}"
!define MUI_FINISHPAGE_NOT_RUN_TEXT "Не запускать"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Russian"

Var DeleteUserData

; --- XP: $LOCALAPPDATA есть только с Vista; при его отсутствии — %APPDATA% ---
Function .onInit
  ${If} $LOCALAPPDATA == ""
    ${IfNot} ${FileExists} "$INSTDIR\${APP_EXE}"
      StrCpy $INSTDIR "$APPDATA\KDS Fan Launcher"
    ${EndIf}
  ${Else}
    ${IfNot} ${FileExists} "$INSTDIR\${APP_EXE}"
      StrCpy $INSTDIR "$LOCALAPPDATA\KDS Fan Launcher"
    ${EndIf}
  ${EndIf}
  ; предупреждение, если уже запущен экземпляр
  ${If} ${FileExists} "$INSTDIR\${APP_EXE}"
    nsExec::ExecToStack 'tasklist /FI "IMAGENAME eq ${APP_EXE}" /NH'
    Pop $0
    Pop $1
    ${If} $0 == 0
      ${GetLine} $1 0 $2
      ${If} $2 != ""
        MessageBox MB_ICONSTOP "${APP_NAME} уже запущен.\r\nЗакройте лаунчер и запустите установщик снова."
        Abort
      ${EndIf}
    ${EndIf}
  ${EndIf}
FunctionEnd

Section "Install"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File /oname=${APP_EXE} "payload\${APP_EXE}"
  File /oname=README.md "payload\README.md"
  File /oname=house-512.png "payload\house-512.png"
  File /oname=LICENSE "payload\LICENSE"
  File /oname=app.ico "payload\app.ico"

  ; ярлыки (по желанию пользователя: можно удалить руками/через «Параметры — ярлыки»)
  CreateShortcut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\app.ico" 1
  CreateShortcut "$SMPROGRAMS\${APP_NAME}.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\app.ico" 1

  ; запись в реестр для «Программы и компоненты» и повторного запуска
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "${APP_NAME}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${APP_VER}"
  WriteRegStr HKCU "${UNINST_KEY}" "Publisher" "${PUBLISHER}"
  WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE}"
  WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
  WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

; --- удаление: сначала спрашиваем про пользовательские данные ---
Function un.onInit
  MessageBox MB_YESNO|MB_ICONQUESTION "Удалить также пользовательские данные?\r\n\r\nБудет удалено: launcher.ini, speedrun-pb.ini, backups\, kds-launcher-data.json и логи в папке программы.\r\n\r\n«Нет» — оставить эти файлы и папки (программа удалится, данные останутся)." $0
  ${If} $0 == "yes"
    StrCpy $DeleteUserData 1
  ${Else}
    StrCpy $DeleteUserData 0
  ${EndIf}
FunctionEnd

Section "Uninstall"
  SetShellVarContext current
  Delete "$DESKTOP\${APP_NAME}.lnk"
  Delete "$SMPROGRAMS\${APP_NAME}.lnk"
  RMDir "$SMPROGRAMS\${APP_NAME}"  ; пустая папка меню «Пуск»
  Delete "$INSTDIR\${APP_EXE}"
  Delete "$INSTDIR\README.md"
  Delete "$INSTDIR\house-512.png"
  Delete "$INSTDIR\LICENSE"
  Delete "$INSTDIR\app.ico"
  Delete "$INSTDIR\Uninstall.exe"
  DeleteRegKey HKCU "${UNINST_KEY}"

  ${If} $DeleteUserData == 1
    Delete "$INSTDIR\launcher.ini"
    Delete "$INSTDIR\speedrun-pb.ini"
    Delete "$INSTDIR\kds-launcher-data.json"
    Delete "$INSTDIR\*.log"
    RMDir /r "$INSTDIR\backups"
  ${EndIf}
  RMDir "$INSTDIR"
SectionEnd