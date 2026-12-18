#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
sdk=${SDKROOT:-../tools/MacOSX14.5.sdk}
export LD_LIBRARY_PATH="$PWD/../tools/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
export PATH="$PWD/../tools/usr/lib/llvm-19/bin:$PATH"
frameworks=()
for f in Cocoa Foundation IOKit Security QuartzCore Metal MetalKit Accelerate CoreAudio CoreMIDI AudioToolbox AudioUnit CoreVideo CoreGraphics CoreText CoreFoundation SystemConfiguration ImageIO Carbon; do frameworks+=(-framework "$f"); done
for arch in arm64 x86_64; do
 d=build-out/$arch
 clang -target "$arch-apple-macos11.0" -isysroot "$sdk" -O2 -fvisibility=hidden -c Build/os_version_check.c -o "$d/Runtime.o"
 clang -DNDEBUG=1 -include Build/Config.h -I"${JUCE_DIR:-../JUCE-8.0.10}/modules" -target "$arch-apple-macos11.0" -isysroot "$sdk" -O2 -fvisibility=hidden -c "${JUCE_DIR:-../JUCE-8.0.10}/modules/juce_graphics/juce_graphics_Sheenbidi.c" -o "$d/juce_Sheen.o"
 clang -target "$arch-apple-macos11.0" -c Build/Artwork.S -o "$d/Art.o"
 for format in component vst3; do
  if test "$format" = component; then client=("$d"/AU_*.o); else client=("$d"/VST3.o); fi
  ld64.lld -bundle -arch "$arch" -platform_version macos 11.0 14.5 -syslibroot "$sdk" -dead_strip -no_adhoc_codesign \
   -o "$d/$format" "$d/"juce*.o "$d/Runtime.o" "$d/Rift.o" "$d/Art.o" "${client[@]}" -lc++ -lSystem -lobjc -lz -liconv "${frameworks[@]}"
 done
done
for format in component vst3; do
 path="build-out/RIFT.$format/Contents"
 mkdir -p "$path/MacOS" "$path/Resources"
 llvm-lipo -create build-out/{arm64,x86_64}/"$format" -output "$path/MacOS/RIFT"
 chmod 755 "$path/MacOS/RIFT"
 python3 Build/metadata.py "$format" "$path/Info.plist"
 ../tools/rcodesign sign "build-out/RIFT.$format"
done
