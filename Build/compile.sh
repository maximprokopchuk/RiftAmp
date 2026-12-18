#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mod=${JUCE_DIR:-../JUCE-8.0.10}/modules
sdk=${SDKROOT:-../tools/MacOSX14.5.sdk}
export LD_LIBRARY_PATH="$PWD/../tools/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
export PATH="$PWD/../tools/usr/lib/llvm-19/bin:$PATH"
mkdir -p build-out/{arm64,x86_64}
arch=$1
unit=$2
dest=build-out/$arch
flags=(-target "$arch-apple-macos11.0" -isysroot "$sdk" -isystem "$sdk/usr/include/c++/v1" -std=c++17 -DNDEBUG=1 -O2 -fvisibility=hidden -fvisibility-inlines-hidden -I"$mod" -I"$mod/juce_audio_plugin_client/AU" -I"$mod/juce_audio_processors/format_types/VST3_SDK" -include Build/Config.h -fblocks -Wno-deprecated-declarations -Wno-unknown-warning-option)
case "$unit" in
AU*) flags+=(-DJucePlugin_Build_AU=1); src="$mod/juce_audio_plugin_client/juce_audio_plugin_client_${unit}.mm";;
VST3) flags+=(-DJucePlugin_Build_VST3=1); src="$mod/juce_audio_plugin_client/juce_audio_plugin_client_VST3.mm";;
Rift) src=Source/Rift.cpp;;
Art) src=build-out/Art.cpp;;
juce_*_*) if test -f "$mod/$unit/$unit.mm"; then src="$mod/$unit/$unit.mm"; else src="$mod/${unit%_*}/$unit.cpp"; fi;;
*) src="$mod/$unit/$unit.mm";;
esac
echo "$arch $src"
clang++ "${flags[@]}" -c "$src" -o "$dest/$unit.o" 
