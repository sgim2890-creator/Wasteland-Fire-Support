# Wasteland Fire Support 3.5.2 빌드

## x64 Release

Windows x64에서 Visual Studio 2022의 C++ 데스크톱 워크로드, v143, Windows SDK와 리소스 컴파일러, CMake 3.21 이상, Python 3.9 이상을 설치합니다. HUD 검사는 Node.js가 필요합니다. 확인한 조합은 MSVC 19.44.35227, SDK 10.0.26100.0, CMake 4.5.1, Python 3.13.5, Node.js 22.16.0입니다.

소스 루트에서 PowerShell로 실행합니다. 표준 라이브러리와 포함된 Prisma UI API 헤더로 컴파일합니다. CommonLibF4, 게임 본체, F4SE SDK, Address Library, Creation Kit 및 음성 파일은 DLL 빌드에 필요하지 않습니다.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --clean-first --parallel
ctest --test-dir build -C Release --output-on-failure
node hud_test.cjs
python -B -X utf8 -c "import package; package.generated()"
```

- DLL은 `build/Release/WastelandFireSupport.dll`입니다. 빌드 폴더의 PDB, MAP, LIB, 테스트 실행 파일은 설치하지 않습니다.
- CTest는 임시 디렉터리에서 디코더용 무음 샘플과 효과음 테스트 데이터를 사용합니다. `tools/Run-Checks.ps1`도 CTest를 호출합니다. 엔진은 모의 객체이며 DLL 내보내기와 메타데이터도 확인합니다.
- `package.generated()`는 임시 폴더에서 경량 플러그인·SEQ·PEX를 만들고 검사합니다. 편집 가능한 원본은 `bridge.py`, `world_quest.py`, `rocket_quest.py`입니다. Papyrus 바이트코드를 직접 구성하므로 별도 PSC가 없습니다. `channel_ids.h`는 생성기와 DLL이 공유합니다.
- 생성물을 직접 확인하려면 별도 작업 사본에서 `python -B -X utf8 bridge.py`를 실행하세요. 현재 폴더의 생성물과 `channel_ids.h`가 다시 작성됩니다. 이어서 `verify_world.py`와 `verify_rocket.py`를 같은 방식으로 실행합니다. 두 검사는 `verify_bridge.py`도 실행합니다.

## 선택 검사와 패키지

`python -B -X utf8 verify_runtime.py --help`에서 인수를 확인합니다. 첫 인수는 설치된 Fallout4.exe, 둘째는 해당 버전의 Address Library BIN 파일입니다. 로컬에서 두 파일만 읽습니다. `WFS_MESH_ARCHIVE` 환경변수에 설치된 게임의 원본 메시 BA2 파일을 지정하면 CTest에서 임시 로터 생성을 추가 검사합니다. 생성된 NIF를 공유하지 마세요.

배포용 소스에는 WAV가 없습니다. 본인에게 사용 권한이 있는 동일 버전의 음성 포함 모드에서 `Sound/FX/WastelandFireSupport`를 별도 작업 폴더에 준비합니다. 그 디렉터리의 경로를 PowerShell 변수 `$audio`에 지정합니다. 다음 명령은 생성물을 다시 확인한 뒤 새 ZIP을 만들며 기존 ZIP은 덮어쓰지 않습니다.

```powershell
python -B -X utf8 package.py --audio "$audio"
Get-FileHash -Algorithm SHA256 dist/WastelandFireSupport-v3.5.2-AE-MO2-KR.zip
```

자동 소스 압축 파일과 직접 첨부한 소스 ZIP은 개발용입니다. DLL, WAV, 게임 데이터 또는 별도 모드를 포함하지 않습니다. 다른 런타임으로 포팅하려면 주소, 구조체, 입력과 카메라 동작을 다시 검토하세요. [사용 조건](PERMISSIONS.md)과 [에셋 조건](ASSET_LICENSE.md)을 확인하세요.

## English

Run the commands above from the source root on Windows x64 with VS 2022 v143, the Windows SDK, CMake 3.21+ and Python 3.9+. Node.js runs the mock HUD. No game files are required to build or run the basic tests. The DLL uses the static MSVC runtime. The Python scripts assemble the quest records and bytecode directly.

For optional runtime verification, pass the installed executable and matching database to `verify_runtime.py`. To assemble a private package, supply the matching authorized audio folder to `package.py --audio`. Rebuilding the DLL does not grant asset redistribution rights. A runtime port requires independent validation of the ABI and offsets.
