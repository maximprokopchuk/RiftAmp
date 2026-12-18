#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mod=../JUCE-8.0.10/modules
dest=build-out/linux
inc=../linux/usr/include
export LD_LIBRARY_PATH="$PWD/../tools/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
export PATH="$PWD/../tools/usr/lib/llvm-19/bin:$PATH"
mkdir -p $dest
flags=(-I"$inc" -I"$inc/freetype2" -I"$mod" -std=c++17 -DNDEBUG=1 -O0 -fPIC -DJUCE_USE_XSHM=0 -DJUCE_USE_XRENDER=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -include Build/Config.h -Wno-deprecated-declarations)
if test "$#" -gt 0; then
 unit=$1
 if test -f "$mod/$unit/$unit.cpp"; then src="$mod/$unit/$unit.cpp"; else src="$mod/${unit%_*}/$unit.cpp"; fi
 echo "$src"
 clang++ "${flags[@]}" -c "$src" -o "$dest/$unit.o"
 exit
fi
for unit in juce_graphics_Harfbuzz juce_graphics juce_gui_basics juce_gui_extra juce_audio_processors juce_audio_basics juce_events juce_data_structures juce_core juce_core_CompilationTime; do
 if ! test -s "$dest/$unit.o"; then echo "$unit"; fi
done | xargs -r -n1 -P2 bash Build/linux-test.sh
clang -DNDEBUG=1 -include Build/Config.h -I"$mod" -c "$mod/juce_graphics/juce_graphics_Sheenbidi.c" -o "$dest/juce_Sheen.o"
clang -c Build/Artwork.S -o "$dest/Art.o"
clang++ "${flags[@]}" Tests/host.cpp "$dest/"*.o -o "$dest/screens" -lpthread -ldl -lrt -l:libfontconfig.so.1 -l:libfreetype.so.6 -l:libX11.so.6 -l:libXext.so.6
XDG_CACHE_HOME="$PWD/build-out/cache" "$dest/screens"
