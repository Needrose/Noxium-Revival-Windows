#!/usr/bin/env bash
set -Eeuo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

if [[ "$(uname -s)" != "Darwin" ]]; then
    echo "install.sh must be run on macOS." >&2
    exit 1
fi

for tool in git cmake codesign; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Required tool not found: $tool" >&2
        exit 1
    fi
done

if [[ ! -d /Applications/Roblox.app ]]; then
    echo "Roblox.app was not found in /Applications. Install Roblox before running this script." >&2
    exit 1
fi

echo "Signing Roblox..."
"$ROOT_DIR/codesign.sh"

echo "Building the backend..."
"$ROOT_DIR/backend/build.sh"

echo "Roblox signing and backend build complete."
