#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
for arch in arm64 x86_64; do
 for unit in AU_1 AU_2 VST3 juce_core juce_graphics_Harfbuzz juce_graphics juce_gui_basics juce_gui_extra juce_audio_processors juce_audio_basics juce_events juce_data_structures juce_core_CompilationTime; do
   if ! test -s "build-out/$arch/$unit.o"; then echo "$arch $unit"; fi
 done
done | xargs -r -n2 -P4 bash Build/compile.sh
