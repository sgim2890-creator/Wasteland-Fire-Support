# Wasteland Fire Support v3.5.2 Classic

Fallout 4의 야외에서 상공 카메라로 포격 좌표를 지정하거나 버티버드 편대가 지나갈 경로를 그리는 F4SE 모드입니다. 한국어 HUD와 무전으로 요청부터 공격 종료까지 안내합니다.

[최신 공개 릴리스](https://github.com/sgim2890-creator/Wasteland-Fire-Support/releases/latest) · [변경 내역](CHANGELOG.md) · [검증 범위](VALIDATION.md) · [빌드](BUILD.md) · [English](#english)

> **첫 실행은 별도 세이브에서 하세요.** MO2용 ZIP은 기본적으로 실포격 설정입니다. 모의 시험은 게임을 종료한 상태에서 `F4SE/Plugins/WastelandFireSupport.ini`의 `[WFS]` 아래 `DryRun=1`로 바꿉니다. 편대 공격은 경로를 한 번 클릭하면 바로 확정됩니다.

## 설치와 업데이트

| 준비물 | 사용 범위 |
| --- | --- |
| [Fallout 4](https://store.steampowered.com/app/377160/Fallout_4/) Steam AE 1.11.240.0, Windows x64 | 이 런타임 전용입니다. 다른 버전은 별도 포팅이 필요합니다. |
| [F4SE 0.7.9](https://f4se.silverlock.org/) | 필수입니다. MO2에서 `f4se_loader.exe`로 실행합니다. |
| [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327) | 필수입니다. `F4SE/Plugins/version-1-11-240-0.bin`이 필요합니다. |
| [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454) | 편대 기총소사와 전체 전술 HUD에 필요합니다. 포격은 간소화된 Windows HUD로도 사용할 수 있습니다. |
| [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497) | 게임 안에서 설정을 바꿀 때 필요합니다. 각 모드는 게임 버전에 맞게 별도로 설치하세요. |

1. 진행 중인 지원을 끝내고 게임을 종료합니다. 같은 이름의 `.fos`와 `.f4se`를 함께 백업합니다.
2. 이전 WFS와 별도 음성 교체본을 끄세요. **`WastelandFireSupport-v3.5.2-AE-MO2-KR.zip`**을 MO2의 압축 파일 설치로 새 모드에 넣습니다. ZIP 최상위가 Data 폴더의 내용입니다. `Source` 파일은 개발자용입니다.
3. 모드와 경량 플래그가 붙은 `WFS_Support.esp`를 활성화합니다. MO2의 Data 탭에서 DLL·INI·ESP·Scripts·Seq·MCM·PrismaUI_F4·Sound가 이 버전에서 오는지 확인합니다. Overwrite에 남은 이전 설정도 확인하세요.
4. v0.2.0에서 올리는 경우 퀘스트와 음성 파일 구성이 바뀝니다. 기존 INI를 덮어쓰지 말고 필요한 값만 옮깁니다. MCM 변경분은 `MCM/Settings/WastelandFireSupport.ini`에 별도로 남을 수 있습니다. 기존 설정은 따로 보관하고 새 기본값부터 확인하세요.
5. F4SE로 시작해 열린 야외에서 시험합니다. 모의 시험 후 실포격으로 전환할 때는 게임을 종료하고 `DryRun=0`으로 복원합니다. 포격과 편대 모두 이미 발생한 피해는 취소할 수 없습니다.

## 기본 조작

| 상황 | 입력과 결과 |
| --- | --- |
| 지원 요청 | **H**로 열고 휠 또는 ↑↓로 방식을 선택합니다. 좌클릭 또는 Enter로 진입합니다. |
| 상공 조준 | WASD와 마우스로 이동합니다. 포격에서는 Shift로 가속하고 휠 또는 Page Up/Down으로 높이를 조절합니다. **R**은 조준점 주변의 적 탐지입니다. |
| 포격 | 좌클릭으로 최대 8개 지점을 차례로 추가합니다. 우클릭으로 마지막 지점을 지우고 **Enter**로 전체를 승인합니다. |
| 편대 | Shift+휠로 방향, Ctrl+휠로 길이를 바꿉니다. 휠로 확대·축소하고 휠 클릭으로 배율을 초기화합니다. **좌클릭 또는 Enter로 즉시 승인**합니다. 승인 전 우클릭은 선택 화면으로 돌아갑니다. |
| 관전 | 조기 종료를 허용한 경우 우클릭으로 카메라만 복귀합니다. 남은 공격은 계속됩니다. |
| 취소와 복구 | **Y**로 요청 또는 남은 공격을 취소합니다. 긴급 복구는 **End**입니다. Esc는 WFS 취소 키가 아닙니다. |

기본 조준 제한은 60초입니다. 지정할 수 있는 지점 수는 포탄 수와 8 중 작은 값입니다. 기본 포탄 8발이 지정 순서를 반복합니다. 예를 들어 세 지점을 고르면 1 → 2 → 3 → 1 → 2 → 3 → 1 → 2 순서입니다. 각 지점 첫 발은 중심을 우선하고 후속탄에는 기본 15m 분산을 적용합니다. 탐지 기본값은 반경 50m, 표시 10초, 재사용 대기 5초입니다.

## MCM과 무전

MCM → Wasteland Fire Support에서 요청·탐지·취소·확정 키, 지원 조건, 포탄 수와 피해, 감속, 관전, 편대, 음량과 자막을 조정합니다. 변경분은 임무가 없을 때 읽습니다. 네 키가 중복되면 기본 조합으로 돌아갑니다. 다른 모드나 게임의 단축키는 자동으로 변경하지 않습니다.

기본은 무제한 지원과 대기시간 0초입니다. 미닛맨 연동은 소유한 정착지의 포대 유무를 요청 시 확인합니다. `[Debug]`의 `Enabled`는 무제한 지원과 알림에도 쓰입니다. 진단 단축키는 `[WFS]`의 `Debug=0`으로 꺼져 있습니다.

한국어 무전은 AI 합성 음성을 사용합니다. 23개 이벤트에 25개 대사와 대응 자막이 있습니다. 무전 필터를 끄면 원음 파일을 사용합니다. 게임의 폭발음은 게임 음량을 따릅니다. [오디오 파일 구성](Audio.txt)과 [에셋 조건](ASSET_LICENSE.md)을 확인하세요.

## 알려진 제한과 제거

- 로드된 야외 셀과 유효한 충돌면에서만 조준합니다. 장소별 별도 금지 목록은 없습니다. 아군이나 중립 NPC가 가까우면 경고하거나 개별 타격을 생략할 수 있습니다. 다른 모드의 피해 변경과 이동 중인 NPC까지 보호한다고 보장할 수 없습니다.
- 카메라, 시간 배율, 입력, HUD를 바꾸는 모드와 충돌할 수 있습니다. Prisma 화면이 사라지거나 3D 로딩이 늦으면 경로나 기체 표시가 끊길 수 있습니다. **기체가 보이지 않아도 공격이 계속될 수 있습니다.**
- 설치된 게임 아카이브에서 회전용 메시를 로컬로 만듭니다. 생성하거나 확인할 수 없으면 정적 기체를 사용합니다. MO2 Overwrite에 생긴 `Meshes/WastelandFireSupport/Flight304.nif`는 재배포하지 마세요.
- 예광탄 수와 지면 효과 슬라이더 값은 현재 HUD가 그리는 수량에 반영되지 않습니다. 게임 내 킬·경험치, 카메라 복구와 세이브 호환성은 [검증 범위](VALIDATION.md)를 참고하세요.
- 복구가 안 되면 저장하지 말고 종료합니다. 제거 시 임무 종료 후 게임을 닫고 WFS를 비활성화하세요. 별도 설정과 생성 메시의 소유 모드를 확인하세요. 이전 버전으로 돌아갈 때는 해당 버전과 업데이트 전 세이브 쌍을 함께 복원하는 편이 안전합니다.

## 개발과 제보

[빌드 안내](BUILD.md)에 따라 VS 2022, Windows SDK, CMake, Python으로 x64 Release를 빌드할 수 있습니다. [Issues](https://github.com/sgim2890-creator/Wasteland-Fire-Support/issues)에 게임·F4SE·WFS 버전, 모의 여부, 지원 방식, 재현 순서와 예상·실제 동작을 적어 주세요. 로그는 관련 줄만 발췌하고 사용자명, 경로, 계정 정보와 메모리 주소는 지우세요.

## English

Wasteland Fire Support adds overhead artillery targeting and a Vertibird strafing route to Fallout 4. Use Steam 1.11.240.0 on Windows x64 with F4SE 0.7.9 and the matching Address Library. Install Prisma UI F4 for strafing and the full HUD. MCM is optional for configuration. Voices, subtitles and the main interface are in Korean.

Finish active missions, quit and back up the matching save and F4SE co-save. Disable older WFS files, install the **AE-MO2-KR** archive separately, enable WFS_Support.esp and run F4SE through MO2. Start with fresh settings. The default is live fire. Test on a separate save with `DryRun=1` first.

Press H, scroll or use the arrow keys to select support, then click or press Enter. Pan with WASD and the mouse, zoom with the wheel and scan with R. For artillery, click up to eight points, right-click to undo and press Enter to approve. For aircraft, use Shift+wheel for direction and Ctrl+wheel for length. A click or Enter commits the route immediately. Right-click during observation leaves the attack running. Y cancels remaining attacks. End requests emergency recovery.

Camera, time and input mods may conflict. Only loaded exterior cells are supported. Missing aircraft visuals do not guarantee that fire has stopped. Restore the previous mod and save pair to roll back. See [build instructions](BUILD.md), [changes](CHANGELOG.md) and [validation limits](VALIDATION.md).

## 제작자와 이용 조건

제작자 [sgim2890-creator](https://github.com/sgim2890-creator/Wasteland-Fire-Support) · [크레딧](Credits.txt) · [외부 구성 요소](THIRD_PARTY.md) · [사용·포팅 조건](PERMISSIONS.md) · [에셋](ASSET_LICENSE.md)

개인 수정과 저작자·원본 링크를 표시한 Fallout 4 런타임 호환 포팅은 기존 정책을 따릅니다. [MIT 고지](NOTICE.txt)는 해당 CommonLibF4 참고 자료에 적용됩니다. WFS 파일의 일반 재배포에는 별도 조건이 있습니다.

비공식 팬 모드입니다. 충돌, 입력 이상, 저장 손실이 발생할 수 있습니다. [한국어 면책 안내](Disclaimer_KR.txt) · [English disclaimer](Disclaimer_EN.txt)

THIS MATERIAL IS NOT MADE, GUARANTEED OR SUPPORTED BY THE PUBLISHER OF THE SOFTWARE OR ITS AFFILIATES.
