#!/bin/bash
set -euo pipefail
curl -fsSL --retry 3 https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/8.0.10 -o juce-8.0.10.tar.gz
echo "a84149d99dbb7ac04c0fc9a87ef0e61155416d6e13e09ae34bc7e829e1f650fd  juce-8.0.10.tar.gz" | sha256sum -c -
tar xzf juce-8.0.10.tar.gz -C ..
