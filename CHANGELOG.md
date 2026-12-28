# v5.0.1 – Critical Hotfix

## Critical Hotfix · 긴급 수정

The player confirmed support calls working in the PDA-R3 build. The installer preserves the tested DLL 5.0.1.2. It contains all WFS assets.

- Fixed rejected calls with multiple equipped weapon entries. The visual PDA tracks the entire set and detects replacements.
- Resolve the quest's PDA by its reference ID, with the cell list as a fallback. If the model cannot be resolved before holstering, WFS can continue to targeting after verified cleanup.
- Removed legacy external input ownership and ticket callbacks. WFS handles H, wheel selection, costs and cancellation locally. Scoring off skips payment. Enabled scoring charges points or a support ticket.
- Added request diagnostics to WastelandFireSupport.log.

기존 포격 호출 중단 문제를 수정했습니다. 여러 장비를 함께 추적하고 PDA 참조를 직접 조회합니다. WFS가 선택과 비용을 독립 처리합니다. 기존 연동 설정 5는 독립 자유 호출로 처리합니다. 무료 호출은 점수 시스템을 끄세요. 재사용 대기시간은 별도입니다.


# v5.0.0 — Tactical Terminal Update



- Call while moving with first-person PDA animation, weapon holster/draw transitions, LCD feedback, new control sounds and Korean radio.
- Hold H, scroll and release. Standalone HUD, score popups, kill bonuses, per-support tickets and persistent cooldowns work without WCB. Free calls are the default. Korean MCM offers six policies including optional WCB.
- Direct artillery and Vertibird runs, or enter a gunship with a cinematic, multiple optics, a 33 mm cannon and reinforcements.
- Improved camera and time restoration, input ownership, duplicate charge protection and audio caching. Artillery approval skips the omitted loading sound.

See [installation requirements](README.md). Back up saves and settings. Replace the old installation, enable all three WFS plugins and test on a copied save. Legacy WCB takes over support input and scoring.

## 주요 변경

- 이동 중 양손으로 전술 PDA를 조작합니다. 무기 수납과 복귀, 액정, 조작음과 한국어 무전이 연결됩니다.
- H를 누른 채 휠로 선택하고 놓아 호출합니다. WCB 없이 독립 HUD와 점수 팝업, 처치 보너스, 지원별 호출권과 대기시간 저장을 이용할 수 있습니다. 기본 자유 호출을 포함해 한국어 MCM에서 여섯 방식을 선택합니다.
- 야포와 편대 기총소사에 건십 진입 영상, 시야 전환, 33mm 기관포와 증원군을 더했습니다.
- 카메라와 시간 복구, 입력 중복 방지, 호출권 차감과 음원 캐싱을 개선했습니다. 별도 장전음 없이 야포 승인이 진행됩니다.

세이브와 설정을 백업하고 구버전을 교체한 뒤 WFS 플러그인 3개를 켜세요. 세이브 복사본으로 먼저 확인하세요. 구형 WCB 동시 사용 시 입력과 점수는 WCB가 관리합니다.

[English](https://github.com/sgim2890-creator/Wasteland-Fire-Support/blob/main/README.md) · [한국어](https://github.com/sgim2890-creator/Wasteland-Fire-Support/blob/main/README_KO.md)

# Wasteland Fire Support v3.5.2 Classic

## v0.2.0 Stable 이후

### 추가

- H로 포격 또는 버티버드 편대 기총소사를 선택합니다. 편대는 Prisma UI F4에서 직선 경로를 지정하며, 기체 1~3대와 경로 폭·길이·방향을 설정합니다.
- 첫 포탄 추적과 착탄 감속, 전체 포격 관전, 편대 줌과 로터 회전을 추가했습니다. 시각용 미사일과 실제 포격 피해는 따로 처리합니다.
- 전용 월드·미사일 퀘스트와 스크립트 두 개를 추가했습니다. 포대 확인 퀘스트와 F4SE 저장 레코드 형식은 유지합니다.
- MCM 필드가 14개에서 58개로 늘었습니다. 카메라, 편대와 한국어 무전 설정이 포함됩니다. 두 개의 기존 효과 슬라이더는 현재 HUD에 반영되지 않습니다.

### 변경 및 개선

- Y는 승인 이후에도 남은 공격을 중단합니다. 공격을 유지한 채 관전만 종료하려면 우클릭하세요. 기존의 최대 8개 포격 지점과 R 탐지는 유지됩니다.
- PlayerDamage와 FriendlyDamage 기본값을 1에서 0으로 변경했습니다. 승인과 타격 시점을 구분하며, 실제 타격 직전에는 플레이어나 비적대 NPC가 보호 범위 안에 있으면 타격을 생략합니다.
- 이전 녹음 네 개를 한국어 합성 무전 23개 이벤트, 25개 대사로 교체했습니다. 수신 필터와 자막, 플레이어 발화, 효과음 음량을 조정할 수 있습니다. 이전 개별 WAV 이름을 그대로 사용하지 않습니다.
- 기본 상승 시간을 1초에서 0.6초로, 요청 간 제한을 500ms에서 250ms로 줄였습니다. 키를 놓은 뒤 80ms 이상 대기합니다. HUD 전송 버퍼, 정지 조준 원, GDI 리소스 및 무전 파일 탐색 결과를 재사용합니다. 실제 게임 FPS 개선 폭은 측정하지 않았습니다.
- 설치된 게임 파일에서 전용 로터 메시를 만듭니다. 사용할 수 없으면 정적 기체로 전환합니다. 원본 게임 리소스는 설치 ZIP에 포함하지 않습니다.

### 수정

- 관측 중 짧은 클릭과 키 입력을 다음 검사까지 보존합니다. 자동 반복과 종료 후 남은 입력을 걸러냅니다. 시점 전환 직전 취소와 상태 변화를 다시 확인합니다.
- 확인 대기 중 무전 순서를 관리하고, 재생 시점을 넘긴 탄착 경고와 기총 대사를 건너뜁니다. 임무가 끝나거나 취소되면 임시 객체 정리를 요청합니다.
- 배포 설정에서 F7, 숫자 키패드 8·9·+의 진단 동작을 끕니다. 기본 무제한 지원은 유지했습니다. 이전 실험용 패드와 그 설정은 이 버전에 포함되지 않습니다.

### 검증과 업데이트

게임과 F4SE 버전은 유지합니다. ESP와 스크립트 구성이 바뀌어 전체 모드를 교체해야 합니다. [설치 방법](README.md)과 [검증 범위](VALIDATION.md)를 확인하세요.

## English summary

Compared with v0.2.0, Classic adds route-based Vertibird support, first-shell tracking, formation cameras and two additional quest scripts. It replaces the four earlier recordings with Korean synthetic radio and expands the MCM configuration. Y aborts remaining attacks. Right-click skips observation while attacks continue. Short input handling, HUD updates and radio sequencing have changed. The release defaults disable four diagnostic shortcuts. Replace all older files together and test on a separate save.

---

# Wasteland Fire Support v0.2.0 Stable

## Changes since v0.1.11

- Queue up to eight targets. Left click adds, right click undoes, Enter confirms and Y cancels. Use End for emergency recovery.
- Scan nearby hostiles with R. The optional Prisma UI F4 view displays the tactical overlay. MCM exposes 14 settings. The optional Minutemen mode checks owned workshop artillery using a new light plugin and quest.
- Reuse cell checks during a scan, skip duplicate HUD updates and markers, and defer audio buffer reuse until playback releases it. Pause time no longer consumes the spectator strike delay.
- Reject partial save records, clear stale state on failed loads and preserve loaded charges during an immediate re-save. Validate F4SE serialization callbacks before registering. Reduce routine logging.

## v0.1.11 이후 변경점

- 최대 8개 좌표를 순서대로 지정합니다. **좌클릭은 추가, 우클릭은 되돌리기, Enter는 확정, Y는 취소**입니다. 긴급 복구는 End입니다.
- R 적 탐지, Prisma UI F4 전술 화면, MCM 설정과 미닛맨 포대 확인 옵션을 지원합니다. 기본 설정은 무제한 실탄입니다.
- 관전 일시 정지, 오디오 버퍼 회수와 중복 화면 갱신을 개선했습니다. 불완전한 저장 레코드와 로드 실패, 로드 직후 다시 저장하는 상황을 처리합니다.
