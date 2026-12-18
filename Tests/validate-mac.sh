#!/bin/bash
set -euo pipefail
p=/Library/Audio/Plug-Ins/Components/RIFT.component
for path in "$p" /Library/Audio/Plug-Ins/VST3/RIFT.vst3; do
  codesign --verify --strict --verbose=2 "$path"
  lipo "$path/Contents/MacOS/RIFT" -verify_arch arm64 x86_64
done
plutil -p "$p/Contents/Info.plist"
nm -gU "$p/Contents/MacOS/RIFT" | grep RIFTAUFactory
# macOS updates the Audio Unit registry asynchronously after package installation.
# Only in an isolated GitHub job, ask the user's registrar to restart if stale.
for attempt in 1 2 3 4 5; do
  auval -a >build-native/au-list.txt
  if grep 'Rft1' build-native/au-list.txt; then break; fi
  if [[ "$attempt" == 3 && "${GITHUB_ACTIONS:-}" == true && "${RUNNER_ENVIRONMENT:-}" == github-hosted ]]; then
    killall -u "$USER" -TERM AudioComponentRegistrar || true
  fi
  sleep 4
done
auval -v aufx Rft1 RftA 2>&1 | tee build-native/auval.txt
grep -q 'AU VALIDATION SUCCEEDED' build-native/auval.txt
