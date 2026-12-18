"""Small compatibility port for JUCE 8.0.10 on x64 LLVM-MinGW 20261215."""
from pathlib import Path
import shutil, os
dest=Path("build-out/windows/modules")
if not dest.exists():
    shutil.copytree(Path(os.getenv("JUCE_DIR","../JUCE-8.0.10"))/"modules",dest)
def replace(path,a,b):
    f=dest/path
    src=f.read_bytes()
    if a.encode() not in src:
        assert b.encode() in src,path
        return
    f.write_bytes(src.replace(a.encode(),b.encode()))
replace("juce_core/system/juce_TargetPlatform.h",'#error "MinGW is not supported. Please use an alternative compiler."','#define JUCE_64BIT 1')
replace('juce_core/juce_core.cpp','<Dbghelp.h>','<dbghelp.h>')
# This unused constructor is ill-formed after array-to-pointer decay.
replace('juce_audio_processors/processors/juce_AudioPluginInstance.h','AudioPluginInstance (const short channelLayoutList[numLayouts][2]) : AudioProcessor (channelLayoutList) {}','AudioPluginInstance (const short (&)[numLayouts][2]) = delete;')
# These Windows SDK constants are missing from the cross-toolchain headers.
replace('juce_graphics/native/juce_Direct2DImage_windows.cpp','effect->SetValue (D2D1_SATURATION_PROP_SATURATION, 0.0f);','effect->SetValue (static_cast<UINT32> (0), 0.0f);')
replace('juce_gui_basics/native/accessibility/juce_UIATextProvider_windows.h','return CaretPosition_Unknown;','return 0;')
replace('juce_gui_basics/native/accessibility/juce_UIATextProvider_windows.h','return CaretPosition_EndOfLine;','return 1;')
replace('juce_gui_basics/native/accessibility/juce_UIATextProvider_windows.h','return CaretPosition_BeginningOfLine;','return 2;')
