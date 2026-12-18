#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p ../cross/windows ../cross/deps build-out/installers
(
  cd ../cross
  fetch(){
    curl -fsSL --retry 3 "$1" -o "$2"
    echo "$3  $2" | sha256sum -c -
  }
  fetch https://deb.debian.org/debian/pool/main/n/nsis/nsis_3.11-1_amd64.deb nsis.deb e6eb6ffb70f0df09e95dedb2d2cf55ad3c2679f7c2ae357d0c00cc4c83178690
  fetch https://deb.debian.org/debian/pool/main/n/nsis/nsis-common_3.11-1_all.deb nsis-common.deb 103a3284c1a5356efa0aba90fdfc391c3cde8e7df8726377cef0f98471584047
  dpkg-deb -x nsis.deb deps
  dpkg-deb -x nsis-common.deb deps
)
export NSISDIR="$PWD/../cross/deps/usr/share/nsis"
../cross/deps/usr/bin/makensis -V3 -INPUTCHARSET UTF8 Installers/RIFT.nsi
