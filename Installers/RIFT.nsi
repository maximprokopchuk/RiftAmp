Unicode true
Target amd64-unicode
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"
!define VERSION "0.25.1"
!define REGROOT "Software\Microsoft\Windows\CurrentVersion\Uninstall\RiftAudio.RIFT"
!define BUNDLE "$COMMONFILES64\VST3\RIFT.vst3"
!define BIN "$COMMONFILES64\VST3"
!define APP "$PROGRAMFILES64\Rift Audio\RIFT"
Name "RIFT + VST3"
OutFile "..\build-out\installers\RIFT-${VERSION}-Windows-x64.exe"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
SetCompressorDictSize 16
ManifestDPIAware true
VIProductVersion "0.25.1.0"
VIAddVersionKey "ProductName" "RIFT + VST3"
VIAddVersionKey "CompanyName" "Rift Audio"
VIAddVersionKey "FileDescription" "RIFT + VST3 installer (64-bit)"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Rift Audio / AGPL-3.0"
BrandingText "RIFT  /  0.25.1 beta"
ShowInstDetails nevershow
ShowUninstDetails nevershow
!define MUI_ICON "..\Assets\Icon\RIFT.ico"
!define MUI_UNICON "..\Assets\Icon\RIFT.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEPAGE_TITLE "$(StartTitle)"
!define MUI_WELCOMEPAGE_TEXT "$(StartText)"
!define MUI_WELCOMEPAGE_BUTTON "$(InstallBtn)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(DoneTitle)"
!define MUI_FINISHPAGE_TEXT "$(DoneText)"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Russian"
LangString StartTitle ${LANG_RUSSIAN} "Установка RIFT"
LangString StartText ${LANG_RUSSIAN} "Соберите гитарный звук из усилителей, кабинетов и эффектов.$\r$\n$\r$\nВ комплекте приложение и эффект VST3 для Windows x64.$\r$\n$\r$\nЗакройте RIFT и DAW перед установкой."
LangString InstallBtn ${LANG_RUSSIAN} "Установить"
LangString DoneTitle ${LANG_RUSSIAN} "RIFT установлен"
LangString DoneText ${LANG_RUSSIAN} "Запустите RIFT из меню «Пуск». Выберите вход гитары и выход, включите Monitor и попробуйте 01 Tight Chugs.$\r$\n$\r$\nВ DAW добавьте эффект RIFT VST3 на аудиодорожку. При необходимости обновите список плагинов."
LangString Failed ${LANG_RUSSIAN} "Закройте DAW и проверьте, нет ли файла с именем RIFT.vst3 в общей папке VST3. Затем повторите установку."
LangString Locked ${LANG_RUSSIAN} "Не удалось удалить RIFT. Закройте все DAW и повторите попытку."
LangString StartTitle ${LANG_ENGLISH} "Install RIFT"
LangString StartText ${LANG_ENGLISH} "Shape your guitar sound with amps, cabinets and effects.$\r$\n$\r$\nIncludes the RIFT app and VST3 effect for Windows x64.$\r$\n$\r$\nClose RIFT and your DAW before continuing."
LangString InstallBtn ${LANG_ENGLISH} "Install"
LangString DoneTitle ${LANG_ENGLISH} "RIFT is installed"
LangString DoneText ${LANG_ENGLISH} "Open RIFT from Start. Select your guitar input and output, turn on Monitor and try 01 Tight Chugs.$\r$\n$\r$\nIn a DAW, add RIFT as a VST3 effect on an audio track. Rescan plug-ins if needed."
LangString Failed ${LANG_ENGLISH} "Close all audio hosts and check for a file named RIFT.vst3 in the shared VST3 folder. Then try again."
LangString Locked ${LANG_ENGLISH} "Unable to remove RIFT. Close all audio hosts and retry."
Section "RIFT + VST3"
  SetRegView 64
  SetShellVarContext all
  SetOverwrite on
  ClearErrors
  IfFileExists "${BUNDLE}\*.*" failed
  CreateDirectory "${BIN}"
  IfErrors failed
  SetOutPath "${BIN}"
  File "..\build-out\windows\RIFT.vst3"
  IfErrors failed
  SetOutPath "${APP}"
  File "..\build-out\app\RIFT.exe"
  CreateShortcut "$SMPROGRAMS\RIFT.lnk" "${APP}\RIFT.exe"
  File /oname=LICENSE.txt "..\LICENSE"
  File "..\INSTALL-RU.txt"
  SetOutPath "${APP}\Licences"
  File "..\Licences\*.*"
  WriteUninstaller "${APP}\Uninstall.exe"
  WriteRegStr HKLM "${REGROOT}" "DisplayName" "RIFT + VST3 (x64)"
  WriteRegStr HKLM "${REGROOT}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "${REGROOT}" "Publisher" "Rift Audio"
  WriteRegStr HKLM "${REGROOT}" "InstallLocation" "${BUNDLE}"
  WriteRegStr HKLM "${REGROOT}" "DisplayIcon" "${APP}\RIFT.exe"
  WriteRegStr HKLM "${REGROOT}" "UninstallString" '"${APP}\Uninstall.exe"'
  WriteRegDWORD HKLM "${REGROOT}" "EstimatedSize" 24600
  WriteRegDWORD HKLM "${REGROOT}" "NoModify" 1
  WriteRegDWORD HKLM "${REGROOT}" "NoRepair" 1
  IfErrors failed
  Goto done
failed:
  MessageBox MB_OK|MB_ICONSTOP "$(Failed)" /SD IDOK
  SetErrorLevel 1
  Abort
done:
SectionEnd
Section "Uninstall"
  SetRegView 64
  SetShellVarContext all
  ClearErrors
  Delete "${APP}\RIFT.exe"
  Delete "${BIN}\RIFT.vst3"
  IfErrors 0 success
  MessageBox MB_OK|MB_ICONSTOP "$(Locked)" /SD IDOK
  SetErrorLevel 1
  Abort
success:
  Delete "$SMPROGRAMS\RIFT.lnk"
  Delete "${APP}\LICENSE.txt"
  Delete "${APP}\INSTALL-RU.txt"
  Delete "${APP}\Licences\AudioUnitSDK.txt"
  Delete "${APP}\Licences\GPL-3.txt"
  Delete "${APP}\Licences\HarfBuzz.txt"
  Delete "${APP}\Licences\JPEG.txt"
  Delete "${APP}\Licences\MuldjordKit.txt"
  Delete "${APP}\Licences\JUCE.md"
  Delete "${APP}\Licences\LLVM.txt"
  Delete "${APP}\Licences\PNG.txt"
  Delete "${APP}\Licences\SheenBidi.txt"
  Delete "${APP}\Licences\VST3.txt"
  Delete "${APP}\Licences\zlib.txt"
  RMDir "${APP}\Licences"
  Delete "${APP}\Uninstall.exe"
  RMDir "${APP}"
  RMDir "$PROGRAMFILES64\Rift Audio"
  DeleteRegKey HKLM "${REGROOT}"
SectionEnd
