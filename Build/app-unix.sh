#!/bin/bash
# Compile JUCE separately from RIFT so app-only edits don't require a new framework build.
set -euo pipefail
cd "$(dirname "$0")/.."
mod=${JUCE_DIR:-../JUCE-8.0.10}/modules
out=build-out/app-core
mkdir -p "$out" build-out/app
units=(core data_structures events graphics gui_basics gui_extra audio_basics audio_processors audio_devices)
common=(-DNDEBUG=1 -include Build/Config.h -I"$mod" -fvisibility=hidden)
flags=(-I"$mod/juce_audio_processors/format_types/VST3_SDK" -std=c++17 -fvisibility-inlines-hidden -Wno-deprecated-declarations)
case "$(uname)" in
 Darwin)
  arch=(-arch x86_64 -arch arm64 -mmacosx-version-min=11.0)
  common+=("${arch[@]}" -O2)
  flags+=(-I"$mod/juce_audio_plugin_client/AU" -I"$mod/juce_audio_processors/format_types/VST3_SDK")
  ext=mm
  ;;
 Linux)
  inc="${X11_HEADERS:-../cross/headers/usr/include}"
  sys="${LINUX_SYSROOT:-$PWD/../cross/sysroot}"
  export LD_LIBRARY_PATH="$PWD/../tools/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
  export PATH="$PWD/../tools/usr/lib/llvm-19/bin:$PATH"
  arch=(--sysroot="$sys" --gcc-toolchain="$sys/usr")
  common+=("${arch[@]}" -I"$inc" -I"$inc/freetype2" -O1 -fPIC -ffunction-sections -fdata-sections -DJUCE_USE_XSHM=0 -DJUCE_USE_XRENDER=0 -DJUCE_USE_XCURSOR=0 -DJUCE_USE_XRANDR=0 -DJUCE_USE_XINERAMA=0)
  ext=cpp
  ;;
esac
if [[ "$1" == core ]]; then
  for unit in "${units[@]}"; do echo "$mod/juce_$unit/juce_$unit.$ext"; done > "$out/sources"
  printf '%s\n' "$mod/juce_graphics/juce_graphics_Harfbuzz.cpp" "$mod/juce_core/juce_core_CompilationTime.cpp" >> "$out/sources"
  xargs -n1 -P3 bash Build/app-unix.sh unit < "$out/sources"
  clang "${common[@]}" -c "$mod/juce_graphics/juce_graphics_Sheenbidi.c" -o "$out/juce_Sheen.o"
  for fmt in VST3 AU_1 AU_2; do
    if [[ "$fmt" != VST3 && "$ext" != mm ]]; then continue; fi
    clang++ "${common[@]}" "${flags[@]}" -DJucePlugin_Build_${fmt%_*}=1 -c "$mod/juce_audio_plugin_client/juce_audio_plugin_client_$fmt.$ext" -o "$out/$fmt.o"
  done
  exit
elif [[ "$1" == unit ]]; then
  clang++ "${common[@]}" "${flags[@]}" -c "$2" -o "$out/$(basename "${2%.*}").o"
  exit
fi
if [[ "$ext" == cpp ]]; then
  # Isolate distribution curl headers from the pinned sysroot and use the
  # system's libcurl at runtime. No link dependency for offline operation.
  mkdir -p "build-out/includes/$1"
  headers="$PWD/../cross/curl-headers/usr/include/x86_64-linux-gnu/curl"
  [[ -f "$headers/curl.h" ]] || headers=/usr/include/x86_64-linux-gnu/curl
  cp -R "$headers" "build-out/includes/$1/"
  flags+=("-Ibuild-out/includes/$1")
fi

if [[ "$1" =~ ^(library|host|tone|chain_view|nam|foot|faces|power_view|parallel_view|drum_view|pedal_view|trained|next|diagnostics|song|scenes|graph_view|master_eq_view|nam_library|stage|integration|flow)$ ]]; then
  clang "${arch[@]}" -c Build/Artwork.S -o "build-out/app/$1-Art.o"
  clang++ "${common[@]}" "${flags[@]}" -O0 -c "Tests/$1.cpp" -o "build-out/app/$1.o"
  clang++ "${arch[@]}" -fuse-ld=lld -Wl,--gc-sections "$out"/juce_*.o "build-out/app/$1-Art.o" "build-out/app/$1.o" -o "build-out/app/$1" -l:libpthread.so.0 -l:libdl.so.2 -l:librt.so.1 -l:libfontconfig.so.1 -l:libfreetype.so.6 -l:libX11.so.6 -l:libXext.so.6 -l:libasound.so.2
  XDG_CACHE_HOME="$PWD/build-out/cache" "build-out/app/$1"
  exit
fi
clang "${arch[@]}" -c Build/Artwork.S -o build-out/app/Art.o
extra=()
if [[ "$ext" == mm ]]; then
  for f in Cocoa Foundation IOKit Security QuartzCore Metal MetalKit Accelerate CoreAudio CoreMIDI AudioToolbox AudioUnit CoreVideo CoreGraphics CoreText CoreFoundation SystemConfiguration ImageIO Carbon AVFoundation; do extra+=(-framework "$f"); done
  extra+=(-lz -liconv -Wl,-dead_strip)
  clang++ "${common[@]}" "${flags[@]}" -x objective-c++ -c Source/App.cpp -o build-out/app/App.o
else
  extra+=(-fuse-ld=lld -Wl,--gc-sections,-z,relro,-z,now -s -l:libpthread.so.0 -l:libdl.so.2 -l:librt.so.1 -l:libfontconfig.so.1 -l:libfreetype.so.6 -l:libX11.so.6 -l:libXext.so.6 -l:libasound.so.2)
  clang++ "${common[@]}" "${flags[@]}" -O3 -c Source/App.cpp -o build-out/app/App.o
fi
clang++ "${arch[@]}" "$out"/juce_*.o build-out/app/{Art,App}.o "${extra[@]}" -o build-out/app/RIFT
if [[ "$1" == suite ]]; then
  clang++ "${common[@]}" "${flags[@]}" -O3 -c Source/Rift.cpp -o build-out/app/Rift.o
  base=("$out"/juce_*.o build-out/app/{Art,Rift}.o)
  if [[ "$ext" == mm ]]; then
    for fmt in component vst3 app; do
      path="build-out/app/RIFT.$fmt/Contents"
      mkdir -p "$path"/{MacOS,Resources}
      case "$fmt" in
        app) cp build-out/app/RIFT "$path/MacOS/RIFT"
             bash Build/icon-mac.sh "$path/Resources/RIFT.icns" ;;
        component) clang++ "${arch[@]}" -bundle "${base[@]}" "$out"/AU_*.o "${extra[@]}" -o "$path/MacOS/RIFT" ;;
        vst3) clang++ "${arch[@]}" -bundle "${base[@]}" "$out/VST3.o" "${extra[@]}" -o "$path/MacOS/RIFT" ;;
      esac
      cp Licences/MuldjordKit.txt Licences/TONE3000.txt "$path/Resources/"
      python3 Build/metadata.py "$fmt" "$path/Info.plist"
      codesign --force --sign - "build-out/app/RIFT.$fmt"
      codesign --verify --strict "build-out/app/RIFT.$fmt"
      lipo "$path/MacOS/RIFT" -verify_arch arm64 x86_64
    done
  else
    dir=build-out/linux-release/RIFT.vst3/Contents/x86_64-linux
    mkdir -p "$dir"
    clang++ "${arch[@]}" -shared -Wl,--no-undefined "${base[@]}" "$out/VST3.o" "${extra[@]}" -o "$dir/RIFT.so"
  fi
fi
