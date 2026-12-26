Unicode true
ManifestDPIAware true

!include "MUI2.nsh"
!include "WinMessages.nsh"

!define APP_NAME "Keyzen 打字课"
!define APP_VERSION "1.1.0"
!define APP_EXE "Keyzen.exe"
!define PUBLISHER "Keyzen"
!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Keyzen"

Name "${APP_NAME}"
Caption "${APP_NAME} ${APP_VERSION}"
OutFile "${OUTDIR}\Keyzen-${APP_VERSION}-setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Keyzen"
InstallDirRegKey HKCU "Software\Keyzen" "InstallDir"
RequestExecutionLevel user
SetCompressor /SOLID lzma
SetCompressorDictSize 32
BrandingText "${APP_NAME} ${APP_VERSION}"
Icon "${ICON}"
UninstallIcon "${ICON}"

VIProductVersion "1.1.0.0"
VIAddVersionKey "ProductName" "${APP_NAME}"
VIAddVersionKey "CompanyName" "${PUBLISHER}"
VIAddVersionKey "FileDescription" "${APP_NAME} 安装程序"
VIAddVersionKey "FileVersion" "${APP_VERSION}"
VIAddVersionKey "ProductVersion" "${APP_VERSION}"
VIAddVersionKey "LegalCopyright" ""

!define MUI_ABORTWARNING
!define MUI_ICON "${ICON}"
!define MUI_UNICON "${ICON}"
!define MUI_WELCOMEPAGE_TITLE "安装 ${APP_NAME}"
!define MUI_WELCOMEPAGE_TEXT "安装程序将把 ${APP_NAME} 安装到本机。单击“下一步”继续"
!define MUI_DIRECTORYPAGE_TEXT_TOP "选择安装位置"
!define MUI_FINISHPAGE_TITLE "安装完成"
!define MUI_FINISHPAGE_TEXT "${APP_NAME} 已安装"
!define MUI_FINISHPAGE_RUN "$INSTDIR\${APP_EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "运行 ${APP_NAME}"
!define MUI_FINISHPAGE_NOREBOOTSUPPORT
!define MUI_UNTEXT_CONFIRM_TITLE "卸载 ${APP_NAME}"
!define MUI_UNTEXT_CONFIRM_TEXT "将移除程序与安装目录中的文件。用户进度不会删除"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "SimpChinese"

Function CloseRunningApp
    FindWindow $0 "KeyzenMainWindow" ""
    StrCmp $0 0 close_done
    SendMessage $0 ${WM_CLOSE} 0 0
    Sleep 1000
    FindWindow $0 "KeyzenMainWindow" ""
    StrCmp $0 0 close_done
    nsExec::Exec '"$SYSDIR\taskkill.exe" /F /IM Keyzen.exe'
    Pop $0
    Sleep 500
close_done:
FunctionEnd

Function .onInit
    Call CloseRunningApp
FunctionEnd

Section "主程序" SEC_APP
    SectionIn RO
    SetShellVarContext current
    CreateDirectory "$INSTDIR"
    SetOutPath "$INSTDIR"

    Call CloseRunningApp
    SetOverwrite on
    IfFileExists "$INSTDIR\${APP_EXE}" 0 no_old_exe
    SetFileAttributes "$INSTDIR\${APP_EXE}" NORMAL
    Delete "$INSTDIR\${APP_EXE}"
no_old_exe:
    File /r "${SRCDIR}\*.*"
    WriteUninstaller "$INSTDIR\Uninstall.exe"

    CreateDirectory "$SMPROGRAMS\Keyzen 打字课"
    CreateShortCut "$SMPROGRAMS\Keyzen 打字课\Keyzen 打字课.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0
    CreateShortCut "$SMPROGRAMS\Keyzen 打字课\卸载 Keyzen.lnk" "$INSTDIR\Uninstall.exe"
    CreateShortCut "$DESKTOP\Keyzen 打字课.lnk" "$INSTDIR\${APP_EXE}" "" "$INSTDIR\${APP_EXE}" 0

    WriteRegStr HKCU "Software\Keyzen" "InstallDir" "$INSTDIR"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayName" "${APP_NAME}"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayVersion" "${APP_VERSION}"
    WriteRegStr HKCU "${UNINST_KEY}" "Publisher" "${PUBLISHER}"
    WriteRegStr HKCU "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\${APP_EXE}"
    WriteRegStr HKCU "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${UNINST_KEY}" "UninstallString" "$\"$INSTDIR\Uninstall.exe$\""
    WriteRegStr HKCU "${UNINST_KEY}" "QuietUninstallString" "$\"$INSTDIR\Uninstall.exe$\" /S"
    WriteRegDWORD HKCU "${UNINST_KEY}" "NoModify" 1
    WriteRegDWORD HKCU "${UNINST_KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
    SetShellVarContext current
    Delete "$INSTDIR\${APP_EXE}"
    Delete "$INSTDIR\README.md"
    Delete "$INSTDIR\THIRD_PARTY.md"
    Delete "$INSTDIR\start.bat"
    Delete "$INSTDIR\Uninstall.exe"
    RMDir /r "$INSTDIR\data"
    RMDir "$INSTDIR"

    Delete "$SMPROGRAMS\Keyzen 打字课\Keyzen 打字课.lnk"
    Delete "$SMPROGRAMS\Keyzen 打字课\卸载 Keyzen.lnk"
    RMDir "$SMPROGRAMS\Keyzen 打字课"
    Delete "$DESKTOP\Keyzen 打字课.lnk"

    DeleteRegKey HKCU "${UNINST_KEY}"
    DeleteRegKey HKCU "Software\Keyzen"
SectionEnd

