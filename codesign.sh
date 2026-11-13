#!/bin/bash
set -e

rbx="/Applications/Roblox.app"

pkill -9 -f '/Roblox.app/Contents/MacOS/' || true
pkill -9 -f '/RobloxMenuBar.app/Contents/' || true
defaults delete com.roblox.RobloxPlayerChannel www.roblox.com 2>/dev/null || true

codesign --remove-signature "$rbx"
codesign --force --deep --sign - "$rbx"
codesign --verify --deep --strict "$rbx"