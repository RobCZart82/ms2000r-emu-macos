#!/bin/bash
set -euo pipefail
if [[ $# != 2 || ! $1 =~ ^(arm64|x86_64)$ ]]; then
    echo "Usage: $0 arm64|x86_64 ROM_DIRECTORY" >&2
    exit 2
fi
roms=$(cd "$2" && pwd)
[[ -f "$roms/flash.bin" ]] || { echo 'Missing flash.bin' >&2; exit 1; }
cd "$(dirname "$0")/../.."
build="$PWD/build-$1.nosync"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
clang++ -arch "$1" -std=c++17 packaging/test-macos-rom-home.cpp -o "$scratch/home-test"
"$scratch/home-test" "$scratch"
ARCH="$1" bash packaging/check-macos-loaders.sh "$build"
clang++ -arch "$1" -std=c++17 tools/macos/au-smoke.cpp -framework AudioToolbox -framework CoreFoundation -o "$scratch/au-smoke"
export MS2K_HOME="$scratch/roms"
mkdir "$MS2K_HOME"
cp "$roms/flash.bin" "$MS2K_HOME/"
for file in boot-362.bin boot-362.ms2000.bin hd44780_a00.bin; do
    for dir in "full FW" "Full FW" .; do
        if [[ -f "$roms/$dir/$file" ]]; then
            cp "$roms/$dir/$file" "$MS2K_HOME/"
            break
        fi
    done
done
[[ -f "$MS2K_HOME/boot-362.bin" || -f "$MS2K_HOME/boot-362.ms2000.bin" ]] || exit 1
cd "$scratch"
"$build/source/plugin/MS2000R_HostTest_artefacts/Release/MS2000R_HostTest" "$build/VST3_multi/MS2000R.vst3" "$PWD/vst3.wav" 48000 512 10
./au-smoke "$build/AU_multi/MS2000R.component/Contents/MacOS/MS2000R"
MS2K_MODEL=R MS2K_MIDIIN='4:C008;4.3:903C64;6:803C00' "$build/MS2000R.app/Contents/MacOS/ms2000_emulator" --headless --quiet-boot --duration 8 --render-test "$PWD/app.wav"
for file in vst3 app; do
    afconvert "$file.wav" "$file-pcm.wav" -f WAVE -d LEI16
    python3 - "$file-pcm.wav" <<'PY'
import array, sys, wave
with wave.open(sys.argv[1]) as f:
    f.setpos(4 * f.getframerate())
    peak = max(map(abs, array.array('h', f.readframes(2 * f.getframerate()))))
    print(sys.argv[1], 'peak', peak)
    if peak < 32:
        sys.exit('Silent render')
PY
done
