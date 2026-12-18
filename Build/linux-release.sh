#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mod=${JUCE_DIR:-../JUCE-8.0.10}/modules
dest=build-out/linux-release
inc=${X11_HEADERS:-../cross/headers/usr/include}
sys=${LINUX_SYSROOT:-$PWD/../cross/sysroot}
export LD_LIBRARY_PATH="$PWD/../tools/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
export PATH="$PWD/../tools/usr/lib/llvm-19/bin:$PATH"
mkdir -p "$dest/RIFT.vst3/Contents/x86_64-linux"
target=(--sysroot="$sys" --gcc-toolchain="$sys/usr")
flags=("${target[@]}" -I"$inc" -I"$inc/freetype2" -I"$mod" -I"$mod/juce_audio_processors/format_types/VST3_SDK" -std=c++17 -DNDEBUG=1 -O1 -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections -fPIC -DJUCE_USE_XSHM=0 -DJUCE_USE_XRENDER=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -include Build/Config.h -Wno-deprecated-declarations)
if test "$#" -gt 0; then
 unit=$1
 case "$unit" in
 VST3) src="$mod/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp"; flags+=(-DJucePlugin_Build_VST3=1);;
 Rift) src=Source/Rift.cpp; flags+=(-O3);;
 *) if [[ -f "$mod/$unit/$unit.cpp" ]]; then src="$mod/$unit/$unit.cpp"; else src="$mod/${unit%_*}/$unit.cpp"; fi;;
 esac
 echo "$src"
 clang++ "${flags[@]}" -c "$src" -o "$dest/$unit.o"
 exit
fi
for unit in juce_gui_basics juce_graphics_Harfbuzz juce_graphics juce_gui_extra juce_audio_processors juce_audio_basics juce_events juce_data_structures juce_core juce_core_CompilationTime VST3 Rift; do
 if ! test -s "$dest/$unit.o"; then echo "$unit"; fi
done | xargs -r -n1 -P3 bash Build/linux-release.sh
clang "${target[@]}" -DNDEBUG=1 -O2 -fPIC -fvisibility=hidden -include Build/Config.h -I"$mod" -c "$mod/juce_graphics/juce_graphics_Sheenbidi.c" -o "$dest/juce_Sheen.o"
clang -c Build/Artwork.S -o "$dest/Art.o"
clang++ "${target[@]}" -shared -fuse-ld=lld -Wl,--no-undefined,--gc-sections,-z,relro,-z,now -s "$dest/"*.o -o "$dest/RIFT.vst3/Contents/x86_64-linux/RIFT.so" -l:libpthread.so.0 -l:libdl.so.2 -l:librt.so.1 -l:libfontconfig.so.1 -l:libfreetype.so.6 -l:libX11.so.6 -l:libXext.so.6
