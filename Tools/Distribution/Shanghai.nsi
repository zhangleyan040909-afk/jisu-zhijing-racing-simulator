; This package is per-user. It never removes user profile data or recursively deletes an
; install folder. The manifest comes from the release payload at build time.
Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "WordFunc.nsh"

!define TITLE "上海 · 极速之境"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\ShanghaiFirstDrive"
!define ICONPATH "..\..\Build\Windows\Application.ico"
!define VC_KEY "SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64"

Name "${TITLE}"
Caption "${TITLE}  ·  ${DISPVER}"
BrandingText "SHANGHAI    /    ${DISPVER}    /    WIN64"
OutFile "${SETUP}"
InstallDir "$LOCALAPPDATA\Programs\Shanghai"
RequestExecutionLevel user
ManifestDPIAware true
ManifestSupportedOS all
SetCompressor /FINAL zlib
SetDatablockOptimize on
CRCCheck force
ShowInstDetails nevershow
ShowUninstDetails nevershow
VIProductVersion "${VERSION}.0"
VIFileVersion "${VERSION}.0"
VIAddVersionKey /LANG=2052 "ProductName" "${TITLE}"
VIAddVersionKey /LANG=2052 "ProductVersion" "${DISPVER}"
VIAddVersionKey /LANG=2052 "FileVersion" "${DISPVER}"
VIAddVersionKey /LANG=2052 "FileDescription" "${TITLE} · 安装程序"
VIAddVersionKey /LANG=2052 "LegalCopyright" "Project Shanghai"
VIAddVersionKey /LANG=2052 "CompanyName" "Project Shanghai"

!define MUI_ICON "${ICONPATH}"
!define MUI_UNICON "${ICONPATH}"
!define MUI_WELCOMEFINISHPAGE_BITMAP "Wizard.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "Wizard.bmp"
!define MUI_ABORTWARNING
!define MUI_TEXTCOLOR "151D29"
!define MUI_WELCOMEPAGE_TITLE "安装《${TITLE}》"
!define MUI_WELCOMEPAGE_TEXT "从清晨的车库出发，在上海国际赛车场完成你的第一个计时圈。$\r$\n$\r$\n游戏将安装到当前 Windows 账户。请选择一个空文件夹，游戏和所需的运行库都已包含在安装包内。$\r$\n$\r$\n如果电脑缺少 Microsoft Visual C++ x64 运行库，系统将单独申请安装权限。"
!insertmacro MUI_PAGE_WELCOME
!define MUI_COMPONENTSPAGE_TEXT_TOP "选择需要的快捷方式。你也可以从 Windows 开始菜单启动游戏。"
!define MUI_COMPONENTSPAGE_TEXT_COMPLIST "安装内容"
!insertmacro MUI_PAGE_COMPONENTS
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckDirectory
!define MUI_DIRECTORYPAGE_TEXT_TOP "请选择当前账户有写入权限的空文件夹。建议保留默认位置。卸载程序会保留你的个人存档。"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "准备就绪"
!define MUI_FINISHPAGE_TEXT "《${TITLE}》已安装。$\r$\n$\r$\n你可以从开始菜单启动游戏，也可以在安装目录查看《驾驶指南》。"
!define MUI_FINISHPAGE_RUN "$INSTDIR\Shanghai.exe"
!define MUI_FINISHPAGE_RUN_TEXT "启动游戏"
!define MUI_FINISHPAGE_RUN_NOTCHECKED
!insertmacro MUI_PAGE_FINISH
!define MUI_UNWELCOMEPAGE_TITLE "卸载《${TITLE}》"
!define MUI_UNWELCOMEPAGE_TEXT "请先关闭游戏。卸载程序会移除游戏文件和本次安装创建的快捷方式，保留个人存档、设置和共享的系统运行库。"
!insertmacro MUI_UNPAGE_WELCOME
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "SimpChinese"

Function .onInit
  SetRegView 64
  SetShellVarContext current
  ${IfNot} ${RunningX64}
  ${OrIfNot} ${AtLeastWin10}
    MessageBox MB_OK|MB_ICONSTOP "请在 64 位 Windows 10 或更新系统上安装。" /SD IDOK
    SetErrorLevel 1633
    Abort
  ${EndIf}
  ReadRegStr $0 HKCU "${KEY}" "InstallLocation"
  ${If} $0 != ""
  ${AndIf} ${FileExists} "$0\Uninstall.exe"
    MessageBox MB_OK|MB_ICONINFORMATION "已安装在 $0。请先卸载原版本，个人存档会保留。" /SD IDOK
    SetErrorLevel 1638
    Abort
  ${EndIf}
FunctionEnd

Function CheckDirectory
  StrLen $0 "$INSTDIR"
  ${If} $0 > 140
    MessageBox MB_OK|MB_ICONEXCLAMATION "路径过长，请选择较短的安装目录。" /SD IDOK
    SetErrorLevel 1619
    Abort
  ${EndIf}
  ClearErrors
  FindFirst $0 $1 "$INSTDIR\*"
  ${DoWhile} $1 != ""
    ${If} $1 != "."
    ${AndIf} $1 != ".."
      FindClose $0
      MessageBox MB_OK|MB_ICONEXCLAMATION "请选择空文件夹，避免覆盖其他文件。" /SD IDOK
      SetErrorLevel 1632
      Abort
    ${EndIf}
    FindNext $0 $1
  ${Loop}
  FindClose $0
  ClearErrors
  CreateDirectory "$INSTDIR"
  ${If} ${Errors}
    MessageBox MB_OK|MB_ICONEXCLAMATION "无法创建此文件夹。请选择当前账户可写入的位置。" /SD IDOK
    SetErrorLevel 1603
    Abort
  ${EndIf}
  SetErrorLevel 0
FunctionEnd

Function HasRuntime
  StrCpy $R0 0
  ReadRegDWORD $0 HKLM "${VC_KEY}" "Installed"
  ${If} $0 == 1
    ReadRegDWORD $1 HKLM "${VC_KEY}" "Major"
    ReadRegDWORD $2 HKLM "${VC_KEY}" "Minor"
    ReadRegDWORD $3 HKLM "${VC_KEY}" "Bld"
    ReadRegDWORD $4 HKLM "${VC_KEY}" "Rbld"
    ${VersionCompare} "$1.$2.$3.$4" "${VCVER}" $5
    ${If} $5 != 2
    ${AndIf} ${FileExists} "$WINDIR\Sysnative\vcruntime140.dll"
    ${AndIf} ${FileExists} "$WINDIR\Sysnative\vcruntime140_1.dll"
    ${AndIf} ${FileExists} "$WINDIR\Sysnative\msvcp140.dll"
      StrCpy $R0 1
    ${EndIf}
  ${EndIf}
FunctionEnd

Function RequireRuntime
  DetailPrint "检查 Microsoft Visual C++ x64 运行库"
  Call HasRuntime
  ${If} $R0 == 1
    Return
  ${EndIf}
  ; A headless install must not open an unexpected UAC dialog.
  IfSilent RuntimeError
  InitPluginsDir
  SetOutPath "$PLUGINSDIR"
  File "/oname=vc_redist.x64.exe" "${PAYLOAD}\Prerequisites\vc_redist.x64.exe"
  ClearErrors
  ExecShellWait "runas" "$PLUGINSDIR\vc_redist.x64.exe" "/install /passive /norestart" SW_SHOWNORMAL $0
  IfErrors RuntimeError
  ${If} $0 == 3010
    SetRebootFlag true
    Return
  ${EndIf}
  Call HasRuntime
  ${If} $R0 == 1
    Return
  ${EndIf}
  RuntimeError:
  MessageBox MB_OK|MB_ICONSTOP "未能安装 Microsoft Visual C++ x64 运行库。请允许安装运行库，或请管理员安装后重试。" /SD IDOK
  SetErrorLevel 1603
  Abort
FunctionEnd

Section "游戏本体和离线运行库" Game
  SectionIn RO
  Call CheckDirectory
  Call RequireRuntime
  SetOutPath "$INSTDIR"
  File /r "${PAYLOAD}\*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "${KEY}" "DisplayName" "${TITLE}"
  WriteRegStr HKCU "${KEY}" "DisplayVersion" "${DISPVER}"
  WriteRegStr HKCU "${KEY}" "DisplayIcon" '"$INSTDIR\Shanghai.exe",0'
  WriteRegStr HKCU "${KEY}" "Publisher" "Project Shanghai"
  WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKCU "${KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
  WriteRegDWORD HKCU "${KEY}" "EstimatedSize" ${SIZEKB}
  ${IfNot} ${FileExists} "$SMPROGRAMS\${TITLE}.lnk"
    ClearErrors
    CreateShortcut "$SMPROGRAMS\${TITLE}.lnk" "$INSTDIR\Shanghai.exe" "" "$INSTDIR\Shanghai.exe" 0
    ${IfNot} ${Errors}
      WriteRegDWORD HKCU "${KEY}" "StartLink" 1
    ${EndIf}
  ${EndIf}
SectionEnd

Section "在桌面创建快捷方式" DesktopIcon
  ${IfNot} ${FileExists} "$DESKTOP\${TITLE}.lnk"
    ClearErrors
    CreateShortcut "$DESKTOP\${TITLE}.lnk" "$INSTDIR\Shanghai.exe" "" "$INSTDIR\Shanghai.exe" 0
    ${IfNot} ${Errors}
      WriteRegDWORD HKCU "${KEY}" "DesktopLink" 1
    ${EndIf}
  ${EndIf}
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${Game} "包括游戏、车库、赛道、工程师语音、驾驶指南和 Microsoft Visual C++ x64 离线运行库。"
  !insertmacro MUI_DESCRIPTION_TEXT ${DesktopIcon} "为当前 Windows 用户创建一个桌面快捷方式。"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Function un.onInit
  SetRegView 64
  SetShellVarContext current
  ReadRegStr $0 HKCU "${KEY}" "InstallLocation"
  ${If} $0 != $INSTDIR
    MessageBox MB_OK|MB_ICONSTOP "请从 Windows 的已安装应用列表中卸载本游戏。" /SD IDOK
    SetErrorLevel 1605
    Abort
  ${EndIf}
FunctionEnd

!macro VerifyClosed Path
  ${If} ${FileExists} "${Path}"
    System::Call 'kernel32::CreateFileW(w "${Path}", i 0x40000000, i 0, p 0, i 3, i 0, p 0) p.r1'
    ${If} $1 == -1
      MessageBox MB_OK|MB_ICONEXCLAMATION "游戏文件正在使用或受保护。请关闭游戏后再次卸载。" /SD IDOK
      SetErrorLevel 32
      Abort
    ${EndIf}
    System::Call 'kernel32::CloseHandle(p r1)'
  ${EndIf}
!macroend

Section "Uninstall"
  ; Probe both executables without modifying them. A live game keeps the image file locked.
  !insertmacro VerifyClosed "$INSTDIR\Shanghai.exe"
  !insertmacro VerifyClosed "$INSTDIR\Shanghai\Binaries\Win64\Shanghai-Win64-Shipping.exe"
  ; Only packaged paths are removed. Empty-directory deletion is intentionally nonrecursive.
  !include "${REMOVE_MANIFEST}"
  ReadRegDWORD $0 HKCU "${KEY}" "DesktopLink"
  ${If} $0 == 1
    Delete "$DESKTOP\${TITLE}.lnk"
  ${EndIf}
  ReadRegDWORD $0 HKCU "${KEY}" "StartLink"
  ${If} $0 == 1
    Delete "$SMPROGRAMS\${TITLE}.lnk"
  ${EndIf}
  DeleteRegKey HKCU "${KEY}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
