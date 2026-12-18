#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mod=../JUCE-8.0.10/modules
dest=build-out/linux
inc=../linux/usr/include
export LD_LIBRARY_PATH="$PWD/../tools/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
export PATH="$PWD/../tools/usr/lib/llvm-19/bin:$PATH"
mkdir -p $dest/RIFT.vst3/Contents/x86_64-linux
flags=(-I"$inc" -I"$inc/freetype2" -I"$mod" -I"$mod/juce_audio_processors/format_types/VST3_SDK" -std=c++17 -DNDEBUG=1 -O2 -fvisibility=hidden -fPIC -DJUCE_USE_XSHM=0 -DJUCE_USE_XRENDER=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0 -include Build/Config.h -Wno-deprecated-declarations)
clang++ "${flags[@]}" -c Source/Rift.cpp -o build-out/LinuxProcessor.o &
pid=$!
clang++ "${flags[@]}" -DJucePlugin_Build_VST3=1 -c "$mod/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp" -o build-out/LinuxVST3.o
wait $pid
clang++ -shared -Wl,--no-undefined build-out/Linux*.o "$dest/"*.o -o "$dest/RIFT.vst3/Contents/x86_64-linux/RIFT.so" -lpthread -ldl -lrt -l:libfontconfig.so.1 -l:libfreetype.so.6 -l:libX11.so.6 -l:libXext.so.6
