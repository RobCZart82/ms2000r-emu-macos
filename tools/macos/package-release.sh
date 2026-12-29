#!/bin/bash
set -euo pipefail
if [[ $# != 2 || ! $1 =~ ^(arm64|x86_64)$ || ! $2 =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Usage: $0 arm64|x86_64 VERSION" >&2
    exit 2
fi
cd "$(dirname "$0")/../.."
export ARCH=$1 PACKAGE_VERSION=$2
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
pkg="out/MS2000R-macOS-v$2-$1.pkg"
./packaging/macos-pkg.sh "build-$1.nosync" "$1" "$2" out
pkgutil --expand-full "$pkg" "$scratch/expanded"
python3 - "$scratch/expanded" <<'PY'
import os
from pathlib import Path
import subprocess
import sys
import xml.etree.ElementTree as ET

root = Path(sys.argv[1])
distribution = ET.parse(root / "Distribution")
options = distribution.find("options").attrib
assert options["hostArchitectures"] == os.environ["ARCH"]
assert options["customize"] == "always"

components = {
    "vst3": ("MS2000R.vst3", "/Library/Audio/Plug-Ins/VST3"),
    "au": ("MS2000R.component", "/Library/Audio/Plug-Ins/Components"),
    "standalone": ("MS2000R.app", "/Applications"),
}
assert [entry.attrib["choice"] for entry in distribution.findall("choices-outline/line")] == list(components)
for name, (bundle, location) in components.items():
    package = root / f"{name}.pkg"
    info = ET.parse(package / "PackageInfo").getroot()
    assert info.attrib["install-location"] == location
    assert info.attrib["version"] == os.environ["PACKAGE_VERSION"]
    payload = package / "Payload"
    assert [entry.name for entry in payload.iterdir()] == [bundle]
    subprocess.run(["codesign", "--verify", "--deep", "--strict", str(payload / bundle)], check=True)
PY
python3 packaging/check-macos-choices.py "$pkg"
