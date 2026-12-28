## Critical Hotfix · 긴급 수정

The player confirmed support calls working in the PDA-R3 build. The installer preserves the tested DLL 5.0.1.2. It contains all WFS assets.

- Fixed rejected calls with multiple equipped weapon entries. The visual PDA tracks the entire set and detects replacements.
- Resolve the quest's PDA by its reference ID, with the cell list as a fallback. If the model cannot be resolved before holstering, WFS can continue to targeting after verified cleanup.
- Removed legacy external input ownership and ticket callbacks. WFS handles H, wheel selection, costs and cancellation locally. Scoring off skips payment. Enabled scoring charges points or a support ticket.
- Added request diagnostics to WastelandFireSupport.log.

기존 포격 호출 중단 문제를 수정했습니다. 여러 장비를 함께 추적하고 PDA 참조를 직접 조회합니다. WFS가 선택과 비용을 독립 처리합니다. 기존 연동 설정 5는 독립 자유 호출로 처리합니다. 무료 호출은 점수 시스템을 끄세요. 재사용 대기시간은 별도입니다.

### Install · 설치
Use Fallout 4 1.11.240.0, [F4SE 0.7.9](https://f4se.silverlock.org/), [Address Library](https://www.nexusmods.com/fallout4/mods/47327) and [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454). [MCM](https://www.nexusmods.com/fallout4/mods/21497) is optional.

Back up the save, F4SE co-save and settings. Disable old versions and patches, then install **Wasteland-Fire-Support-v5.0.1.zip** in MO2. Enable WFS_Support.esp, WFS_Terminal.esp and WFS_Free.esp. Launch via F4SE. Hold H and scroll to choose, then release.

세이브와 F4SE 동반 파일, 설정을 백업하고 구버전과 패치를 비활성화하세요. 위 설치 ZIP만 새 모드로 설치하고 ESP 세 개를 켜세요. GitHub Source code 압축은 개발용입니다. 이전 설치본은 필요 없습니다. 모든 무기 조합에서의 PDA 출력은 미검증입니다.

SHA-256 `280ae012d69cb9bd9a83d9bee34abab02f9ddb40f18e4f7ef8887b65a04d2d8b`
