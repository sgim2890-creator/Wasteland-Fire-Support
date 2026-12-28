# Windows x64 build / 빌드 방법

Install Visual Studio 2022 with Desktop development with C++, Windows SDK, CMake, Python 3.13 and Node.js 22. From the repository root in PowerShell run

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --clean-first
./tools/Run-Checks.ps1
python tools/runtime_check.py $GameExe $AddressBin
python verify_runtime.py $GameExe $AddressBin
python package.py --assets $ExtractedWFS --dll build/Release/WastelandFireSupport.dll --out out
```

Set GameExe and AddressBin to your installed Fallout4.exe and version-1-11-240-0.bin. The offline runtime check needs both files. The installed plugin also checks the database when loading. ExtractedWFS points at the extracted v5.0.1 MO2 root containing Sound and Meshes. The DLL and unit tests build without the game or the media. Packaging verifies assets.json, generates three plugins and their scripts, checks records, writes the archive and checksum, and compares every extracted file. Each run keeps its verification directory in out.

게임과 Address Library 경로는 런타임 검사에만 필요합니다. 패키징 시 공식 v5.0.1 설치본을 푼 폴더를 지정하세요. 개인 설정 파일은 가져오지 않습니다.

The device, foley and media scripts document authoring. Recreating media separately may require private original footage, audio takes, an installed rig, Blender, PyNifly (WR_NIFLY) and Python dependencies listed in individual scripts. Keep game-derived inputs local. Only the verified release media are used by package.py.
