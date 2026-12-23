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
