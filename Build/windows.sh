#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dest=build-out/windows
mod=$dest/modules
export PATH="$PWD/../cross/windows/bin:$PATH"
cc=x86_64-w64-mingw32-clang
cxx=x86_64-w64-mingw32-clang++
flags=(-O2 -DNDEBUG=1 -I"$mod" -I"$mod/juce_audio_processors/format_types/VST3_SDK" -include Build/Config.h -DJUCE_DONT_AUTOLINK_TO_WIN32_LIBRARIES=1 -DWINVER=0x0A00 -D_WIN32_WINNT=0x0A00 -DUNICODE -D_UNICODE -DNOMINMAX -Wno-deprecated-declarations -Wno-macro-redefined -fms-extensions)
if [[ $# -ge 1 ]]; then
 unit=$1
 case "$unit" in
 VST3) src="$mod/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp"; flags+=(-DJucePlugin_Build_VST3=1);;
 Rift) src=Source/Rift.cpp;;
 *) if [[ -f "$mod/$unit/$unit.cpp" ]]; then src="$mod/$unit/$unit.cpp"; else src="$mod/${unit%_*}/$unit.cpp"; fi;;
 esac
 echo "$src"
 "$cxx" "${flags[@]}" -std=c++17 -c "$src" -o "$dest/$unit.o" >"$dest/$unit.log" 2>&1 || { grep 'error:' "$dest/$unit.log" | head -15; exit 1; }
 exit
fi
python3 Build/prepare-windows.py
for u in juce_gui_basics juce_graphics juce_core VST3 juce_graphics_Harfbuzz juce_audio_processors juce_gui_extra juce_audio_basics juce_events juce_data_structures juce_core_CompilationTime Rift; do
 if [[ ! -s "$dest/$u.o" ]]; then echo "$u"; fi
done | xargs -P4 -r -n1 bash Build/windows.sh
"$cc" "${flags[@]}" -c "$mod/juce_graphics/juce_graphics_Sheenbidi.c" -o "$dest/Sheen.o"
"$cc" -c Build/artwin.S -o "$dest/Art.o"
"$cxx" -std=c++17 -O2 -c Build/windows-guids.cpp -o "$dest/Guids.o"
"$cxx" -shared -static -s "$dest"/*.o -o "$dest/RIFT.vst3" -luser32 -lkernel32 -ladvapi32 -lwininet -lws2_32 -lversion -lshlwapi -lwinmm -lole32 -loleaut32 -lcomdlg32 -lshell32 -lgdi32 -limm32 -lcomctl32 -ldwrite -ld2d1 -ldxgi -ld3d11 -ldcomp -ldxguid -ldwmapi -luuid -lwinspool -lvfw32 -ldbghelp -lcrypt32 -liphlpapi -lsetupapi
