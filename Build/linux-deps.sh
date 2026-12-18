#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dest="$PWD/../cross"
mkdir -p "$dest"/{bin,sysroot,headers,packages}
while read -r dir digest url; do
  file="$dest/packages/${url##*/}"
  curl -fsSL --retry 3 "https://deb.debian.org/debian/$url" -o "$file"
  echo "$digest  $file" | sha256sum -c -
  dpkg-deb -x "$file" "$dest/$dir"
done <Build/debian-packages.txt
ln -sfn ../lib/x86_64-linux-gnu/ld-2.31.so "$dest/sysroot/lib64/ld-linux-x86-64.so.2"
curl -fsSL --retry 3 -o "$dest/nfpm.tar.gz" https://github.com/goreleaser/nfpm/releases/download/v2.49.2/nfpm_2.49.2_Linux_x86_64.tar.gz
echo "494554fc9105c0bcea5c5e8e6cb9b4ac155ff5b22f27501c9e9e8d8803ca1c15  $dest/nfpm.tar.gz" | sha256sum -c -
tar xzf "$dest/nfpm.tar.gz" -C "$dest/bin" nfpm
# Development headers only. Load the installed system libcurl on demand.
curl -fsSL --retry 3 'https://deb.debian.org/debian/pool/main/c/curl/libcurl4-openssl-dev_8.14.1-2+deb13u7_amd64.deb' -o "$dest/packages/curl-headers.deb"
echo "65f5a11aa2d8c21019ea0cc6953b5ea25585fa9fd129b1da23d376e32d642adc  $dest/packages/curl-headers.deb" | sha256sum -c -
dpkg-deb -x "$dest/packages/curl-headers.deb" "$dest/curl-headers"
