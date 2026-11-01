#!/bin/bash
set -e

cd "$(dirname "$0")"
cmake -S . -B build
cmake --build build --parallel
codesign --force --sign - --entitlements ../../entitlements.plist --timestamp=none build/executor
killall RobloxPlayer 2>/dev/null || true
codesign --force --sign - --options runtime --entitlements ../../entitlements.plist --timestamp=none /Applications/Roblox.app
