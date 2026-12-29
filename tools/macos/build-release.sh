#!/bin/bash
set -euo pipefail
[[ $# == 1 && $1 =~ ^(arm64|x86_64)$ ]] || { echo "Usage: $0 arm64|x86_64" >&2; exit 2; }
cd "$(dirname "$0")/../.."
build="$PWD/build-$1.nosync"
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="$1" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DMS2K_BUILD_VST3=ON -DMS2K_MAC_GUI=ON
cmake --build "$build" --target MS2000R_Shim MS2000R_AUShim MS2000R_app MS2000R_HostTest --parallel "${JOBS:-4}"
