# RIFT 0.9.0 beta

Self-contained stereo guitar effect for Logic Pro and REAPER. Original signal path,
speaker models, artwork and presets. RIFT does not use or load Neural DSP software,
its presets or its model weights. See INSTALL-RU.txt for the user guide.

## Native Universal 2 build

Use a Mac with Xcode command line tools, the macOS 14.5 SDK or newer and Python 3.
Unpack the included JUCE archive into the parent directory of this folder.
You can also set JUCE_DIR to an existing JUCE 8.0.10 tree.

```sh
tar xzf ../juce-8.0.10.tar.gz -C ..
bash Build/native-mac.sh
```

Install build-native/RIFT.component and verify with
`auval -v aufx Rft1 RftA`. The VST3 bundle is in build-native/RIFT.vst3.
The manual GitHub Actions workflow runs the native build and AU validation on
a macOS runner. It has not been run as part of this cross-build.

## Reproducing the Linux cross-build

The supplied binaries use Clang/LLD 19.1.7, llvm-lipo, an external macOS 14.5
SDK, Python 3 and apple-codesign 0.29.0 (ad hoc). Set SDKROOT and JUCE_DIR.
Place rcodesign under ../tools, and put LLVM tools on PATH. From this folder run

```sh
bash Build/modules.sh
for a in x86_64 arm64; do bash Build/compile.sh "$a" Rift; done
bash Build/link.sh
python3 Tests/verify.py build-out/RIFT.component build-out/RIFT.vst3
```

Use a fresh build directory after changing compiler flags or JUCE.
The compiler runtime availability shim in Build/os_version_check.c comes
from LLVM compiler-rt 19.1.7. Native builds use Apple's compiler runtime.
The embedded cabinet kernels can be regenerated with Python, SciPy and NumPy
using `python3 Build/cabinets.py`. The supplied PNG is the UI art source.
Knob rotations, metering, readouts and controls are drawn at run time.

## Tests

```sh
c++ -std=c++17 -O3 Tests/engine.cpp -o test && ./test
```

The optional Linux checks use X11 headers, Fontconfig and FreeType. With the JUCE
tree adjacent to this folder, run `bash Build/linux-test.sh`, then
`bash Build/vst-test.sh` and `python3 Tests/host_vst3.py` (pedalboard 0.9.26,
NumPy). The Linux test build is separate from the Mac release. Screen captures
are drawn by the editor running under the test host.

The independent Mach-O verifier checks exported factories, architectures,
minimum target, Info.plist, resource seal and all SHA-256 code pages. The
ad hoc signatures carry no certificate. rcodesign verify 0.29.0 reports an empty
CMS field for these signatures. No Apple trust, Gatekeeper or auval validation
was performed in Linux.

## Licence

RIFT is released under GNU AGPL version 3. JUCE 8.0.10 is used under AGPLv3,
and the embedded VST3 SDK under GPLv3. See LICENSE, Licences and the bundled JUCE
source archive for notices and full dependency sources. JUCE source archive SHA-256
is a84149d99dbb7ac04c0fc9a87ef0e61155416d6e13e09ae34bc7e829e1f650fd.
