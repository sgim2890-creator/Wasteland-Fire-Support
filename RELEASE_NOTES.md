**Install with MO2 / MO2 설치 파일 — Wasteland-Fire-Support-v5.0.0.zip**

Use the attached archive and verify it with SHA256SUMS.txt. GitHub's Source code archives are for development. 자동 생성된 Source code 대신 위 설치 파일을 받으세요.

## Tactical Terminal Update

- Call while moving with first-person PDA animation, weapon holster/draw transitions, LCD feedback, new control sounds and Korean radio.
- Hold H, scroll and release. Standalone HUD, score popups, kill bonuses, per-support tickets and persistent cooldowns work without WCB. Free calls are the default. Korean MCM offers six policies including optional WCB.
- Direct artillery and Vertibird runs, or enter a gunship with a cinematic, multiple optics, a 33 mm cannon and reinforcements.
- Improved camera and time restoration, input ownership, duplicate charge protection and audio caching. Artillery approval skips the omitted loading sound.

## Installation order and downloads

Use **Steam Fallout 4 1.11.240.0 on Windows x64**. Install in this order. Dependencies are separate downloads.

| Order | Component | Requirement and verified version |
| --- | --- | --- |
| 1 | [F4SE](https://f4se.silverlock.org/) | **Required.** Use build 0.7.9 for this runtime. Install the loader in the game folder as directed by F4SE. WFS requires messaging and serialization. |
| 2 | [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327?tab=files) | **Required.** Enable the 1.11.240 database in MO2. WFS checks 43 entries in F4SE/Plugins/version-1-11-240-0.bin at load. |
| 3 | [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454?tab=files) | **Required for the HUD, PDA display and full support controls.** Install the full framework in MO2. WFS requests API V1. The reference archive is labeled 2.2.1.4 and the running plugin reports 2.2.0.0. No numeric minimum for Prisma is enforced. |
| 4 | [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497?tab=files) | **Optional, recommended** for in-game settings. Use the 1.11.240 file. The menu declares minMcmVersion 2. Without MCM, WFS reads any existing overrides or uses defaults. |
| 5 | Wasteland Fire Support | Install the MO2 archive. WCB is optional and only needed for WCB integration. All three WFS plugins have Fallout4.esm as their sole master. Launch through F4SE. |

Back up saves and settings. Replace the old installation, enable all three WFS plugins and test on a copied save. Legacy WCB takes over support input and scoring.

## 주요 변경

- 이동 중 양손으로 전술 PDA를 조작합니다. 무기 수납과 복귀, 액정, 조작음과 한국어 무전이 연결됩니다.
- H를 누른 채 휠로 선택하고 놓아 호출합니다. WCB 없이 독립 HUD와 점수 팝업, 처치 보너스, 지원별 호출권과 대기시간 저장을 이용할 수 있습니다. 기본 자유 호출을 포함해 한국어 MCM에서 여섯 방식을 선택합니다.
- 야포와 편대 기총소사에 건십 진입 영상, 시야 전환, 33mm 기관포와 증원군을 더했습니다.
- 카메라와 시간 복구, 입력 중복 방지, 호출권 차감과 음원 캐싱을 개선했습니다. 별도 장전음 없이 야포 승인이 진행됩니다.

## 설치 순서와 공식 다운로드

**Windows x64, Fallout 4 Steam 1.11.240.0** 기준입니다. 선행 모드는 별도 다운로드가 필요합니다.

| 순서 | 구성 요소 | 필요 여부와 확인 버전 |
| --- | --- | --- |
| 1 | [F4SE](https://f4se.silverlock.org/) | **필수** · 해당 런타임용 0.7.9를 사용하세요. 공식 안내에 따라 게임 폴더에 로더를 설치합니다. WFS는 메시지와 저장 인터페이스를 사용합니다. |
| 2 | [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327?tab=files) | **필수** · 1.11.240용을 MO2에서 켭니다. 시작 시 F4SE/Plugins/version-1-11-240-0.bin의 주소 43개를 검사합니다. |
| 3 | [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454?tab=files) | **HUD·PDA 액정·전체 지원 조작에 필수** · MO2에 프레임워크 전체를 설치하세요. API V1을 사용합니다. 확인한 설치 파일 표기는 2.2.1.4, 실행 로그는 2.2.0.0입니다. 특정 최소 버전 번호를 강제하지 않습니다. |
| 4 | [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497?tab=files) | **선택 권장** · 게임 내 설정 메뉴는 1.11.240용을 사용하세요. 메뉴의 minMcmVersion은 2입니다. 미설치 시 기존 설정 파일이 있으면 읽고 없으면 기본값을 씁니다. |
| 5 | Wasteland Fire Support | MO2로 설치합니다. WCB는 연동할 때만 필요합니다. WFS 플러그인 3개의 마스터는 Fallout4.esm 하나입니다. F4SE로 실행하세요. |

세이브와 설정을 백업하고 구버전을 교체한 뒤 WFS 플러그인 3개를 켜세요. 세이브 복사본으로 먼저 확인하세요. 구형 WCB 동시 사용 시 입력과 점수는 WCB가 관리합니다.

[English](https://github.com/sgim2890-creator/Wasteland-Fire-Support/blob/main/README.md) · [한국어](https://github.com/sgim2890-creator/Wasteland-Fire-Support/blob/main/README_KO.md)
