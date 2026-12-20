#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest=build-out/installers
mkdir -p "$dest" build-out/user/RIFT
nfpm pkg -f Installers/linux.yml -p deb -t "$dest/RIFT-0.23.0-Linux-amd64.deb"
nfpm pkg -f Installers/linux.yml -p rpm -t "$dest/RIFT-0.23.0-Linux-x86_64.rpm"
cp build-out/app/RIFT build-out/user/RIFT/rift
cp -R Assets/Icon/rift-256.png Installers/rift.desktop build-out/linux-release/RIFT.vst3 INSTALL-RU.txt LICENSE Licences Installers/install.sh build-out/user/RIFT/
chmod 755 build-out/user/RIFT/install.sh build-out/user/RIFT/RIFT.vst3/Contents/x86_64-linux/RIFT.so
tar -czf "$dest/RIFT-0.23.0-Linux-x86_64.tar.gz" -C build-out/user RIFT
