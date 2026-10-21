#!/bin/bash
set -e

cd "$(dirname "$0")/.."
cmake -S . -B build -DARCH="${ARCH:-arm64}"
cmake --build build --parallel
codesign --force --sign - --entitlements ../entitlements.plist --timestamp=none build/dumper