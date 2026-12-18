#!/bin/bash
# Script-free system installer. Both plug-ins live under the shared Plug-Ins path.
set -euo pipefail
cd "$(dirname "$0")/.."
dest=build-native
root="$dest/package-root"
mkdir -p "$root/Components" "$root/VST3"
ditto "$dest/RIFT.component" "$root/Components/RIFT.component"
ditto "$dest/RIFT.vst3" "$root/VST3/RIFT.vst3"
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
pkgbuild --root "$root" --install-location /Library/Audio/Plug-Ins \
    --identifier audio.rift.RIFT.plugins --version 0.9.0 --ownership recommended \
    --component-plist "$dest/components.plist" "$dest/RIFT-0.9.0-macOS.pkg"
pkgutil --payload-files "$dest/RIFT-0.9.0-macOS.pkg"
