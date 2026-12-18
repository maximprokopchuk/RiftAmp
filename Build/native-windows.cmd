@echo off
setlocal
cd /d "%~dp0.."
for /f "usebackq tokens=*" %%a in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%a"
if not defined VSROOT exit /b 1
call "%VSROOT%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 || exit /b 1
set "M=..\JUCE-8.0.10\modules"
set "OUT=build-out\windows"
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
set "FLAGS=/nologo /O2 /MT /bigobj /DNDEBUG /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0A00 /DJucePlugin_Build_VST3=1 /I. /FIBuild\Config.h /I%M% /I%M%\juce_audio_processors\format_types\VST3_SDK /utf-8"
cl %FLAGS% /EHsc /std:c++17 /Zc:__cplusplus /MP3 /c /Fo%OUT%\obj\ ^
 %M%\juce_core\juce_core.cpp %M%\juce_core\juce_core_CompilationTime.cpp ^
 %M%\juce_events\juce_events.cpp %M%\juce_data_structures\juce_data_structures.cpp ^
 %M%\juce_graphics\juce_graphics.cpp %M%\juce_graphics\juce_graphics_Harfbuzz.cpp ^
 %M%\juce_gui_basics\juce_gui_basics.cpp %M%\juce_gui_extra\juce_gui_extra.cpp ^
 %M%\juce_audio_basics\juce_audio_basics.cpp %M%\juce_audio_processors\juce_audio_processors.cpp ^
 %M%\juce_audio_plugin_client\juce_audio_plugin_client_VST3.cpp Source\Rift.cpp || exit /b 1
cl %FLAGS% /c /Fo%OUT%\obj\Bidi.obj %M%\juce_graphics\juce_graphics_Sheenbidi.c || exit /b 1
clang -target x86_64-pc-windows-msvc -c Build/artwin.S -o %OUT%\obj\Art.obj || exit /b 1
link /nologo /DLL /MACHINE:X64 /OPT:REF /OPT:ICF /DYNAMICBASE /NXCOMPAT /OUT:%OUT%\RIFT.vst3 %OUT%\obj\*.obj kernel32.lib user32.lib gdi32.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib winspool.lib winmm.lib version.lib ws2_32.lib shlwapi.lib iphlpapi.lib crypt32.lib setupapi.lib || exit /b 1
dumpbin /exports %OUT%\RIFT.vst3 | findstr GetPluginFactory || exit /b 1
