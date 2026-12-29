# Building and testing on macOS

Install Xcode command line tools, CMake and Python 3. The first build fetches JUCE, GLFW and ImGui over the network. Run from a clean checkout. Use Intel hardware with AVX2 or Rosetta on Apple Silicon to run x86_64 tests. Running arm64 requires Apple Silicon.

```bash
git clone https://github.com/RobCZart82/ms2000r-emu-macos.git
cd ms2000r-emu-macos
arch=arm64  # or x86_64
tools/macos/build-release.sh "$arch"
tools/macos/check-release.sh "$arch" "/path/to/your/ROM folder"
tools/macos/package-release.sh "$arch" 1.0.1
```

Replace the example package version with the intended version. Use JOBS=2 for a smaller parallel build. Each architecture has a separate build directory. The package script checks the architecture, signatures, payload, version, destinations and component choices. It writes to `out/` without installing, notarizing or publishing anything.

The local check runs the preferences and loader tests, copies flash.bin, the boot ROM and optional LCD ROM into temporary storage, then checks VST3, AU and standalone output. Use your own firmware outside the checkout. The temporary files are removed on exit. Never upload ROMs or NVRAM. CI runs without firmware and compiles the AU test host. Native DAW discovery, project recall and upgrade tests remain separate.
