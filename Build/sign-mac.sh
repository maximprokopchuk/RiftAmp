#!/bin/bash
# Developer ID distribution, run locally by the account owner. Keep keys in Keychain.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${APP_ID:?Set APP_ID to the full Developer ID Application identity}"
: "${PKG_ID:?Set PKG_ID to the full Developer ID Installer identity}"
: "${PROFILE:?Set PROFILE to the notarytool Keychain profile name}"
[[ "$APP_ID" == "Developer ID Application: "* && "$PKG_ID" == "Developer ID Installer: "* ]]
[[ "$(uname)" == Darwin ]]
out=build-out/app
pkg="$out/RIFT-0.10.0-macOS.pkg"
signed="$out/RIFT-0.10.0-macOS-signed.pkg"
if [[ -f "$signed" || -d "$out/package-root" ]]; then
  echo 'Use a fresh working copy for signing. The existing output was preserved.' >&2
  exit 1
fi
for bundle in RIFT.app RIFT.component RIFT.vst3; do
  test -x "$out/$bundle/Contents/MacOS/RIFT"
  lipo "$out/$bundle/Contents/MacOS/RIFT" -verify_arch arm64 x86_64
done
codesign --force --options runtime --timestamp --sign "$APP_ID" --entitlements Build/audio-input.plist "$out/RIFT.app"
for bundle in RIFT.component RIFT.vst3; do
  codesign --force --options runtime --timestamp --sign "$APP_ID" "$out/$bundle"
done
for bundle in RIFT.app RIFT.component RIFT.vst3; do
  codesign --verify --strict --verbose=2 "$out/$bundle"
done
bash Build/pkg-mac.sh
productsign --sign "$PKG_ID" --timestamp "$pkg" "$signed"
pkgutil --check-signature "$signed"
xcrun notarytool submit "$signed" --keychain-profile "$PROFILE" --wait --output-format plist > "$out/notary.plist"
if [[ "$(plutil -extract status raw "$out/notary.plist")" != Accepted ]]; then
  plutil -p "$out/notary.plist"
  exit 1
fi
xcrun stapler staple "$signed"
xcrun stapler validate "$signed"
spctl --assess --type install -vv "$signed"
shasum -a 256 "$signed"
