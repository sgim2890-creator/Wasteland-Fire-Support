# Wasteland Fire Support v0.2.0 Stable — source build

Use Windows x64, Visual Studio 2022 Desktop development with C++ (v143, Windows SDK and resource compiler), CMake 3.21+, Python 3.9+ and optionally Node.js 22 for the mock HUD test. The reference build uses MSVC 19.44, Windows SDK 10.0.26100 and CMake 4.5.1. No game installation is required to compile. The Prisma UI modder header is under sdk/.

Run in PowerShell at the extracted source root.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --clean-first --parallel
ctest --test-dir build -C Release --output-on-failure
python bridge.py
python verify_bridge.py
python make_ping.py
node hud_test.cjs
```

The Release DLL is build/Release/WastelandFireSupport.dll. Without the author's audio, CTest runs the original decoder tests in a temporary directory using four silent fixtures and freshly generated tones. This does not validate speech, in-game audio devices or the real engine. With the original four WAV files already in sound/, run make_ping.py before CTest.

bridge.py is the editable source for the light plugin, quest bytecode and sequence. It emits WFS_Support.esp, WFSWorkshopCheck.pex and WFS_Support.seq without a Creation Kit installation. verify_bridge.py checks record layout, mock script execution and MCM field IDs. The Node test uses a mock canvas. Neither simulates the game renderer or the full Papyrus VM.

For a private build with speech, obtain the original Stable MO2 package from the author. Copy Request.wav, Received.wav, Coordinates.wav and Approved.wav from Sound/FX/WastelandFireSupport into a local sound directory. Run python package.py from a working tree with the generated files and build/Release present. This writes the Stable MO2 ZIP into a sibling dist directory. Do not publish the recordings separately. Review PERMISSIONS.md and THIRD_PARTY.md before redistribution or porting.

The original PowerShell test entry point tools/Run-Checks.ps1 now delegates to CTest.

The binary requires the specific 1.11.240.0 ABI. Changing only the runtime check does not port the offsets, class layouts, functions or input logic. Validate a port independently.
