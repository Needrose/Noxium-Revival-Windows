#!/bin/bash
set -e

cd "$(dirname "$0")"
cmake -S . -B ../backend/build/dumper -DCMAKE_BUILD_TYPE=Release
cmake --build ../backend/build/dumper --parallel
codesign --force --sign - --entitlements ../entitlements.plist ../backend/build/dumper/dumper
