# Build Wasteland Fire Support 0.1.11

Use a Windows x64 developer machine and a fresh extraction. Run all commands in PowerShell from the directory containing CMakeLists.txt. No game installation, mod manager, network fetch, third-party SDK checkout, package manager or environment-specific CMake variable is needed for compilation.

## Toolchain

- Visual Studio 2022 Community with Desktop development with C++, MSVC v143 x64 and the Windows SDK (including rc.exe).
- The release machine used MSVC tools 14.44.35207, compiler 19.44.35227.0, SDK 10.0.26100.0 and CMake 4.5.1. CMakeLists.txt requires at least 3.21. Same versions are preferable for comparisons.
- C++20, static release CRT (/MT), UTF-8 source files. Explicit system import libraries and runtime dependencies are listed in [THIRD_PARTY.md](THIRD_PARTY.md). Both the DLL and the tests are built by default.

## Compile

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

Check the exit code of each command before continuing. The plugin is `build/Release/WastelandFireSupport.dll`. Its file version is 0.1.11.0. The test executable is `build/Release/checks.exe`. Do not add generated build trees, maps, object files, binaries, PDBs or test recordings to Git. The original build flags embed a local PDB path in the compiled DLL. Inspect any binary separately before sharing it. A rebuild may differ in timestamps, debug identifiers, paths and other build metadata.

## Run the tests without game files

```powershell
.\tools\Run-Checks.ps1 -BuildDir build
```

This source-package helper is separate from the original build. It creates four silent 44.1 kHz mono PCM16 fixtures with the exact frame counts expected by checks.cpp in a unique temporary directory under build/Release, runs checks.exe there with the DLL path, and removes its own fixtures on completion. Use an interactive Windows desktop for the timer and mouse-hook tests. If local policy prevents running the script, use the following original test path with your own private copy of the release recordings.

## Original CTest path with recordings

The unchanged CTest registration uses the **source root** as its working directory. For this test only, copy Request.wav, Received.wav, Coordinates.wav and Approved.wav from Sound/FX/WastelandFireSupport in your own copy of the original release into a local `sound` directory at the source root. Then run:

```powershell
ctest --test-dir build -C Release --output-on-failure
```

Bare CTest without the four recordings in that directory fails the original audio assertions. Never redistribute the recordings with source. The included fixture helper tests the decoder, file sizes, durations and queue logic, not the audible dialogue. Neither test method demonstrates engine compatibility or in-game damage, XP or perk behavior.

## Runtime

Use the matching Steam Fallout 4, F4SE and Address Library versions in THIRD_PARTY.md. In a separate MO2 test mod put the DLL and supplied INI in `F4SE/Plugins` relative to Data. Keep only one active copy. The original release includes the recorded lines for normal play. No ESP or Papyrus compilation is involved. Start with DryRun=1 in [WFS] for a private simulation, then restart through the F4SE loader.

## Release identity

- Published MO2-KR ZIP SHA-256: `d19e0d0004980d800f9c1d87a7a1e52f62bcdf2b97e36335419616535a218257`
- Original published DLL SHA-256: `d04118214e3bf5113f056aebcaf99a6b6a2b4b78c987ac1c2bb2c4a8165e6a24`

The C++ files, headers, version.rc, CMakeLists.txt and INI are copied byte-for-byte from the local release project. checks.cpp includes plugin.cpp for test doubles. Do not compile it into the DLL. Private packaging, local data inspection scripts and work logs are not build inputs.
