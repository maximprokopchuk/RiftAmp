#!/bin/bash
set -euo pipefail
dir=build-out/app/RIFT.iconset
mkdir -p "$dir"
for n in 16 32 128 256 512; do
  sips -s format png -z "$n" "$n" Assets/Icon/RIFT.png --out "$dir/icon_${n}x${n}.png" >/dev/null
  sips -s format png -z "$((n*2))" "$((n*2))" Assets/Icon/RIFT.png --out "$dir/icon_${n}x${n}@2x.png" >/dev/null
done
iconutil -c icns "$dir" -o "$1"
test -s "$1"
