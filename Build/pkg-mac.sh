#!/bin/bash
# Script-free system installer. Both plug-ins live under the shared Plug-Ins path.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=build-out/app
root="$dest/package-root"
plugins="$root/Library/Audio/Plug-Ins"
mkdir -p "$plugins/Components" "$plugins/VST3" "$root/Applications"
ditto "$dest/RIFT.app" "$root/Applications/RIFT.app"
mkdir -p "$root/Library/Application Support/Rift Audio/RIFT"
cp Licences/MuldjordKit.txt Licences/TONE3000.txt "$root/Library/Application Support/Rift Audio/RIFT/"
ditto "$dest/RIFT.component" "$plugins/Components/RIFT.component"
ditto "$dest/RIFT.vst3" "$plugins/VST3/RIFT.vst3"
pkgbuild --analyze --root "$root" "$dest/components.plist"
python3 - "$dest/components.plist" <<'PY'
import plistlib,sys
path=sys.argv[1]
with open(path,'rb') as f: rows=plistlib.load(f)
for item in rows:
    item['BundleIsRelocatable']=False
    item['BundleIsVersionChecked']=True
    item['BundleOverwriteAction']='upgrade'
with open(path,'wb') as f: plistlib.dump(rows,f)
PY
pkgbuild --root "$root" --install-location / \
    --identifier audio.rift.RIFT.plugins --version 0.25.1 --ownership recommended \
    --component-plist "$dest/components.plist" "$dest/RIFT-component.pkg"
pkgutil --payload-files "$dest/RIFT-component.pkg"
productbuild --distribution Installers/Distribution.xml \
    --resources Installers/installer-resources --package-path "$dest" \
    "$dest/RIFT-0.25.1-macOS.pkg"
