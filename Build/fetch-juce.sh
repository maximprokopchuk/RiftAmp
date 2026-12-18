#!/bin/bash
set -euo pipefail
curl -fsSL --retry 3 https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.10 -o juce-8.0.10.tar.gz
echo "a84149d99dbb7ac04c0fc9a87ef0e61155416d6e13e09ae34bc7e829e1f650fd  juce-8.0.10.tar.gz" | { if command -v sha256sum >/dev/null; then sha256sum -c -; else shasum -a 256 -c -; fi; }
tar xzf juce-8.0.10.tar.gz -C ..
