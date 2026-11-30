#!/bin/bash
set -e

cd "$(dirname "$0")"
git submodule update --init --recursive -- deps
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 1
