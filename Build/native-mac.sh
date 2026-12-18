#!/bin/bash
# Native Universal 2 build. Run with Apple's command line tools on a Mac.
set -euo pipefail
cd "$(dirname "$0")/.."
mod="${JUCE_DIR:-../JUCE-8.0.10}/modules"
if [[ ! -f "$mod/juce_core/juce_core.mm" ]]; then echo "Set JUCE_DIR to your JUCE 8.0.10 checkout."; exit 1; fi
out=build-native
mkdir -p "$out/obj"
flags=(-arch x86_64 -arch arm64 -mmacosx-version-min=11.0 -O2 -DNDEBUG=1 -include Build/Config.h -I"$mod" -fvisibility=hidden)
cpp=(-I"$mod/juce_audio_plugin_client/AU" -I"$mod/juce_audio_processors/format_types/VST3_SDK" -std=c++17 -fvisibility-inlines-hidden -Wno-deprecated-declarations)
pids=()
compile() {
  "$@" &
  pids+=("$!")
  if [[ ${#pids[@]} -ge 3 ]]; then
    wait "${pids[0]}"
    pids=("${pids[@]:1}")
  fi
}
obj=()
for u in core data_structures events graphics gui_basics gui_extra audio_basics audio_processors; do
  name=juce_$u
  compile xcrun clang++ "${flags[@]}" "${cpp[@]}" -c "$mod/$name/$name.mm" -o "$out/obj/$u.o"
  obj+=("$out/obj/$u.o")
done
for file in "$mod/juce_graphics/juce_graphics_Harfbuzz.cpp" "$mod/juce_core/juce_core_CompilationTime.cpp" Source/Rift.cpp; do
  target="$out/obj/$(basename "$file").o"
  compile xcrun clang++ "${flags[@]}" "${cpp[@]}" -c "$file" -o "$target"
  obj+=("$target")
done
xcrun clang "${flags[@]}" -c "$mod/juce_graphics/juce_graphics_Sheenbidi.c" -o "$out/obj/bidi.o"
xcrun clang -arch x86_64 -arch arm64 -mmacosx-version-min=11.0 -c Build/Artwork.S -o "$out/obj/Art.o"
obj+=("$out/obj/bidi.o" "$out/obj/Art.o")
for pid in "${pids[@]}"; do wait "$pid"; done
frameworks=()
for f in Cocoa Foundation IOKit Security QuartzCore Metal MetalKit Accelerate CoreAudio CoreMIDI AudioToolbox AudioUnit CoreVideo CoreGraphics CoreText CoreFoundation SystemConfiguration ImageIO Carbon; do frameworks+=(-framework "$f"); done
for fmt in component vst3; do
  path="$out/RIFT.$fmt/Contents"
  mkdir -p "$path/MacOS" "$path/Resources"
  if [[ "$fmt" = component ]];then wrappers=(AU_1 AU_2);kind=AU;else wrappers=(VST3);kind=VST3;fi
  client=()
  for w in "${wrappers[@]}"; do
    xcrun clang++ "${flags[@]}" "${cpp[@]}" -DJucePlugin_Build_${kind}=1 -c "$mod/juce_audio_plugin_client/juce_audio_plugin_client_${w}.mm" -o "$out/obj/$w.o"
    client+=("$out/obj/$w.o")
  done
  xcrun clang++ -arch x86_64 -arch arm64 -mmacosx-version-min=11.0 -Wl,-dead_strip -bundle "${obj[@]}" "${client[@]}" "${frameworks[@]}" -lz -liconv -o "$path/MacOS/RIFT"
  python3 Build/metadata.py "$fmt" "$path/Info.plist"
  codesign --force --sign - "$out/RIFT.$fmt"
  codesign --verify --strict --verbose=2 "$out/RIFT.$fmt"
  lipo -archs "$path/MacOS/RIFT"
done
