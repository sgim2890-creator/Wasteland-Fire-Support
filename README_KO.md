# Wasteland Fire Support v5.0.1 · Tactical Terminal

[최신 정식판 다운로드](https://github.com/sgim2890-creator/Wasteland-Fire-Support/releases/latest) · [English](README.md) · [변경 이력](CHANGELOG.md)

포격 호출 중단을 수정했습니다. WCB와 함께 설치해도 H키, 휠, HUD 및 점수는 WFS가 관리합니다. 두 모드에서 같은 키를 지정하지 마세요. 구버전은 끄고 이 파일 하나만 설치하세요.

**[MO2 전체 설치본 다운로드](https://github.com/sgim2890-creator/Wasteland-Fire-Support/releases/download/v5.0.1/Wasteland-Fire-Support-v5.0.1.zip)** · DLL 5.0.1.2 (PDA-R3)

릴리스 버전을 확인하고 v5.0.1의 Assets에서 **Wasteland-Fire-Support-v5.0.1.zip**을 받으세요. GitHub가 자동으로 만드는 Source code 압축 파일은 개발용입니다.

전술 PDA로 야포와 버티버드 편대를 지휘하고 건십에서 직접 사격할 수 있습니다. 이동하면서 호출하면 무기를 넣고 양손으로 단말기를 조작한 뒤 다시 무기를 듭니다. 전용 액정과 조작음, 한국어 무전이 동작합니다.

## 설치 순서와 공식 다운로드

**Windows x64, Fallout 4 Steam 1.11.240.0** 기준입니다. 선행 모드는 별도 다운로드가 필요합니다.

| 순서 | 구성 요소 | 필요 여부와 확인 버전 |
| --- | --- | --- |
| 1 | [F4SE](https://f4se.silverlock.org/) | **필수** · 해당 런타임용 0.7.9를 사용하세요. 공식 안내에 따라 게임 폴더에 로더를 설치합니다. WFS는 메시지와 저장 인터페이스를 사용합니다. |
| 2 | [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327?tab=files) | **필수** · 1.11.240용을 MO2에서 켭니다. 시작 시 F4SE/Plugins/version-1-11-240-0.bin의 주소 44개를 검사합니다. |
| 3 | [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454?tab=files) | **HUD·PDA 액정·전체 지원 조작에 필수** · MO2에 프레임워크 전체를 설치하세요. API V1을 사용합니다. 확인한 설치 파일 표기는 2.2.1.4, 실행 로그는 2.2.0.0입니다. 특정 최소 버전 번호를 강제하지 않습니다. |
| 4 | [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497?tab=files) | **선택 권장** · 게임 내 설정 메뉴는 1.11.240용을 사용하세요. 메뉴의 minMcmVersion은 2입니다. 미설치 시 기존 설정 파일이 있으면 읽고 없으면 기본값을 씁니다. |
| 5 | Wasteland Fire Support | MO2로 전체 ZIP을 설치하세요. ESP 3개의 마스터는 Fallout4.esm입니다. |

다른 게임 버전은 검증하지 않았습니다.

## 설치와 업데이트

1. 지원이 끝난 상태에서 세이브와 같은 이름의 F4SE 동반 저장 파일, MO2 프로필, 기존 모드와 설정을 백업합니다.
2. 구버전 WFS와 패치를 비활성화하고 MO2에서 새 모드로 설치합니다. 기존 폴더에 병합하면 오래된 파일이 남을 수 있습니다. WFS_Support.esp, WFS_Terminal.esp, WFS_Free.esp를 켜고 MO2에서 F4SE로 실행하세요.
3. 기존 MCM/Settings/WastelandFireSupport.ini는 백업 후 유지하세요. 복사한 세이브에서 호출 방식과 점수 시스템을 확인하세요. 이전 연동 모드 5는 자유 호출로 해석합니다. 설정을 변경하려면 호출 방식을 기본으로 바꾸고 점수 사용 여부를 지정하세요.

## 기본 조작

**H**를 짧게 누르면 현재 지원을 호출합니다. 250ms 동안 누른 채 휠로 바꾸고 놓으면 선택한 지원을 호출합니다. 선택 중 휠의 시점 변경을 차단합니다. 우클릭 또는 Esc로 선택을 취소하세요. 상공에서 WASD와 마우스로 이동하고 휠로 확대하거나 축소합니다. R은 탐지, Y는 종료, End는 긴급 복구입니다.

| 지원 | 사용 방법 | 점수 / 대기시간 / 최대 호출권 |
| --- | --- | --- |
| 야포 | 좌클릭으로 1~8개 지점을 놓고 우클릭으로 되돌립니다. Enter로 확정하면 첫 포탄 추적 또는 전체 포격 관전이 가능합니다. | 500 / 30초 / 1 |
| 버티버드 | Shift+휠로 방향, Ctrl+휠로 길이를 조절합니다. 좌클릭 또는 Enter로 편대 기총소사를 확정합니다. | 900 / 60초 / 1 |
| 건십 | Space로 진입 영상을 건너뜁니다. 좌클릭으로 33mm 기관포를 쏘고 V로 회색조 야간투시 등 시야 모드를 바꿉니다. 적 증원군에 주의하세요. | 2200 / 120초 / 1 |

## 독립 HUD와 한국어 MCM

새 설치는 자유 호출입니다. 점수 시스템 OFF에서는 지정된 재사용 대기시간만 적용됩니다. ON에서는 기본 모드도 비용이 들며 지원별 호출권 모드를 선택하면 해당 호출권을 사용합니다. 기존 점수 ON 사용자도 적용되니 자유 호출을 원하면 OFF로 바꾸세요. F4SE 동반 저장 파일을 보존하세요.

호출키와 유지 시간, 점수와 지원별 조건, HUD 위치·배율·투명도, 팝업, PDA 애니메이션, 무전과 조작음, 건십 컷신과 포탄 추적을 MCM에서 변경하세요.

WFS가 입력과 점수 처리를 담당합니다. 장비 상태를 판독할 수 없으면 PDA 연출을 생략합니다. 카메라 복구 키는 End입니다.

[빌드](BUILD.md) · [검증 범위](VALIDATION.md) · [이용 조건](PERMISSIONS.md) · [자산](ASSET_LICENSES.md) · [크레딧](CREDITS.md) · [면책](Disclaimer_KR.txt)

sgim2890-creator의 비공식 팬 모드입니다. Bethesda와 제휴 관계가 없으며 게임과 선행 모드의 권리는 각 권리자에게 있습니다. AI 보조 개발과 합성 음성을 사용했습니다. 구성에 따라 호환성이 달라집니다. [MIT 고지](NOTICE.txt)와 무보증 조항은 해당 참고 자료에 적용됩니다.
