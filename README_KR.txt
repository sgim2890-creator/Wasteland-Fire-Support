Wasteland Fire Support v0.2.0 Stable  /  Fallout 4 Steam 1.11.240.0

v0.1.11에서 업데이트할 때는 먼저 포격을 끝내고 게임을 종료하세요. MO2에서 이전 버전을 끄고 Stable 설치 ZIP을 새 모드로 설치하세요. 좌클릭은 지점 추가로 바뀌었습니다. Enter로 확정하고 Y로 취소하세요. 기존 INI를 통째로 덮어쓰면 새 설정이 가려질 수 있습니다.
이 패키지는 v0.3.0 개발본을 안정화한 v0.2.0 Stable입니다. 표시 버전이 낮아도 파일명에서 Stable을 확인하세요.
이번 버전은 경량 플래그가 붙은 WFS_Support.esp와 전용 퀘스트를 사용합니다. 설치 전 세이브와 .f4se 파일을 백업하고 별도 세이브에서 먼저 시험하세요. 기존 Scan.wav를 추가하셨다면 별도 모드로 보관하세요.
Mod Configuration Menu 1.11.240을 설치하고 게임 내 MCM → Wasteland Fire Support에서 변경하세요.
https://www.nexusmods.com/fallout4/mods/21497
MCM은 Data/MCM/Settings/WastelandFireSupport.ini에 변경분을 저장합니다. MO2에서 해당 파일을 유지하세요. 변경은 임무가 없는 상태에서 약 1초 안에 적용됩니다.
기본은 무제한, 대기시간 0초입니다. 미닛맨 연동은 H 요청 때 소유 정착지의 실제 포대를 다시 확인합니다. 포대 건설이나 철거 후 다음 요청에 반영됩니다. 배치 인원과 바닐라 사거리는 조건으로 사용하지 않습니다.
포대 확인이 지연되면 ESP와 Scripts/WFSWorkshopCheck.pex, Seq/WFS_Support.seq를 확인하세요. 무제한 모드로 자동 전환되지 않습니다.
기본 피해량 200은 기존 게임의 포격 효과를 그대로 사용합니다. 다른 값은 전용 효과에만 적용됩니다. 실제 피해는 거리, 저항 등 게임 판정에 따라 다릅니다. 효과음 음량은 WFS가 재생하는 파일에 적용되며 폭발음은 게임 음량을 따릅니다.
변경 가능한 키는 요청 H, 탐지 R, 취소 Y, 확정 Enter입니다. 중복이면 기본값을 사용합니다. End는 긴급 복구 고정입니다. ESC는 전술 종료 키가 아닙니다.

전술 HUD와 탐지 전파를 보려면 Fallout 4용 Prisma UI를 별도로 활성화하세요.
https://www.nexusmods.com/fallout4/mods/105454
PrismaUI_F4 API가 없거나 화면이 준비되지 않으면 기존 오버레이를 사용합니다. 기존 오버레이는 적 마커만 추가로 표시합니다.

야외에서 H를 누르고 상승이 끝나면 유효한 지점에 조준한 채 R을 한 번 누르세요.
스캔 시점에 로딩된 반경 50m 안의 적대 NPC가 가까운 순서대로 표시됩니다.
마커는 각 적이 드러난 뒤 10초 동안 유지되며, 카메라를 종료하면 사라집니다. 재사용 대기시간은 5초입니다.
R은 포격을 승인하지 않습니다. 조준 시간은 기본 60초입니다. 좌클릭으로 최대 8곳을 지정하세요. 우클릭은 마지막 지점 삭제, Enter는 확정, Y는 전체 취소입니다.
같은 위치를 여러 번 지정하면 번호가 함께 표시됩니다. 8발을 지정 순서대로 반복 배정합니다. 예를 들어 3곳이면 1→2→3→1→2→3→1→2 순입니다.
각 지점의 첫 발은 지정 위치를 우선하고 이후 포탄에는 기존 분산을 적용합니다. 확정 후 우클릭 또는 Y로 관전을 끝내도 포격은 계속됩니다. 긴급 복구는 End입니다.
기본 설정은 실탄과 무제한 지원입니다. 첫 시험은 [WFS] DryRun=1을 권합니다.

게임 종료 후 F4SE/Plugins/WastelandFireSupport.ini에서 조정하세요.
[PrismaHUD] Enabled는 전술 HUD 사용 여부, RefreshHz는 화면 갱신 상한입니다.
[Scan] Enabled, Key(Windows 가상 키 10진수), RadiusMeters, PulseSeconds, DurationSeconds, CooldownSeconds, Audio를 지원합니다. 기존 단축키와 중복되지 않게 지정하세요.
Sound/FX/WastelandFireSupport/Scan.wav에 직접 녹음한 PCM 16비트 WAV를 넣으면 대사 뒤에 ScanPing.wav를 재생합니다. 대사가 없으면 전자음만 나옵니다. 기존 무전이 재생 중이면 차례를 기다립니다.

Prisma UI 원작 StarkMP, Fallout 4 포트 NomadsReach. 공식 플러그인 API를 사용합니다.
https://github.com/NomadsReach/framework-F4-Conversion
프레임워크와 렌더러는 포함하지 않았습니다. ScanPing.wav는 별도 합성한 전자음입니다.
빌드 및 모의 검사 완료. 실제 게임에서 화면 표시, 위치 정렬, 음향, 입력 및 시간 복구는 확인이 필요합니다.

[폴아웃 4] Wasteland Fire Support 0.2.0 Stable | 상공에서 좌표를 찍고 포격을 관전하는 모드
sgim2890-creator | https://github.com/sgim2890-creator/Wasteland-Fire-Support

야외에서 H를 누르면 카메라가 올라갑니다. 도로나 옥상에 십자선을 맞추고 좌클릭으로 추가한 뒤 Enter를 누르면 무전으로 승인이 떨어지고 포격이 시작됩니다. 관전 중 카메라를 옮겨도 이미 찍어 둔 좌표는 그대로입니다. 미닛맨 퀘스트를 진행하거나 정착지에 포대를 지을 필요는 없습니다.

처음 쓰기 전에
동봉 설정은 처치 조건과 쿨타임이 없는 무제한 모드입니다. Enter로 확정하면 실제로 폭발합니다. 자기 발밑이나 동료 옆에도 찍을 수 있고 아군 경고가 떠도 포격은 진행됩니다. 처음에는 별도 세이브에서 [WFS]의 DryRun=1로 모의 포격을 권합니다. 실탄으로 바꿀 때는 게임을 종료하고 0으로 되돌리세요.

지원 환경과 설치
Fallout 4 (Steam, Windows x64) 1.11.240.0
https://store.steampowered.com/app/377160/Fallout_4/
Fallout 4 Script Extender (F4SE) 0.7.9
https://f4se.silverlock.org/
Address Library for F4SE Plugins — version-1-11-240-0.bin
https://www.nexusmods.com/fallout4/mods/47327?tab=files

세이브와 같은 이름의 .f4se 파일을 먼저 백업하세요. 공식 안내에 맞춰 F4SE를 설치하고 MO2에 Address Library와 이 모드를 설치합니다. 이전 WFS는 끄고 한 버전만 활성화한 뒤 MO2에서 f4se_loader.exe로 실행하세요. MO2 오른쪽 플러그인 목록에서 WFS_Support.esp를 활성화하세요.

조작과 포격 순서
• H로 요청하면 캐릭터는 제자리에 있고 약 1초에 걸쳐 카메라가 50m 정도 올라갑니다. 조준 중에는 기존 게임 속도의 10%로 감속합니다.
• WASD나 마우스로 이동하고 Shift로 가속합니다. 높이는 휠 또는 Page Up / Page Down으로 바꿉니다. 실시간 60초 안에 Enter로 확정하세요.
• 확정하면 감속이 풀립니다. 기본 대기 5초와 승인 무전이 모두 끝나면 지정 지점별 약 15m 분산 반경으로 총 8발을 시도합니다. 실제 충돌면에 따라 일부 탄은 생략될 수 있습니다.
• 확정 후 우클릭이나 Y는 관전만 종료합니다. 포격이 끝나면 마지막으로 생성된 폭발을 기준으로 약 2.5초 후 복귀를 시작합니다. 관전 상한은 30초입니다.
• 시점이나 입력이 돌아오지 않으면 End를 한 번 누르세요. 남은 포격도 중단될 수 있습니다.

처치해서 지원권을 얻고 싶다면
게임을 끄고 MO2에서 이 모드의 F4SE/Plugins/WastelandFireSupport.ini를 여세요. [Debug] 아래 Enabled=false로 바꾸고 [WFS] 아래 DryRun=0을 확인하면 됩니다. 기본 조건은 적대 대상 8명 처치, 처치 간격 180초 이내입니다. 최대 3회 보유, 사용 후 대기시간 30초입니다. 포격으로 지원권이 연쇄 지급되는 것을 줄이기 위해 탄착 직후에는 처치 집계를 잠시 건너뜁니다.

참고 사항과 삭제
한국어 무전 네 대사와 자막을 포함했습니다. 자유 카메라, 시간 배율, 입력 제어를 바꾸는 다른 모드와 충돌할 수 있습니다. HUD가 안 보이면 테두리 없는 창 모드에서 확인해 주세요. 미로딩 지점과 일부 충돌면은 선택할 수 없습니다. 셀을 이동하거나 게임 창을 벗어나면 임무가 중단될 수 있습니다. 이번 버전의 경험치·처치 통계·특전 연동은 인게임 검증이 남아 있습니다.
퀘스트가 포함되므로 삭제 후 설치 전 백업으로 돌아가는 것을 권장합니다. 삭제할 때는 임무를 끝내고 원래 시점으로 돌아온 뒤 게임을 완전히 종료하고 MO2에서 WFS를 꺼 주세요. 공용 선행 모드는 다른 모드가 사용 중이면 그대로 두세요.

제작과 참고 자료
Fallout 4 — Bethesda Game Studios / Bethesda Softworks
F4SE — Ian Patterson, Stephen Abel, Brendan Borthwick
Address Library for F4SE Plugins — Ryan (Fudgyduff)
원본 링크는 위 설치 항목에, 세부 개발 참고 자료는 Credits.txt에 정리했습니다.

모드 기획과 기능 설계, 인게임 테스트와 피드백은 제가 맡았고 한국어 무전 네 대사도 직접 녹음했습니다. 개발 보조 도구로 OpenAI Codex를 사용했습니다. C++ 구현과 테스트 코드의 상당 부분을 생성하고, 플레이 중 발견한 문제를 분석·수정하고, 소개문과 문서 초안을 작성하는 데 활용했습니다.

Wasteland Fire Support는 이 게시물의 제작자가 만든 비공식 팬 모드입니다. Bethesda Game Studios, Bethesda Softworks, ZeniMax Media, Microsoft 및 그 계열사와 제휴한 제품이 아니며, 해당 회사의 공식 승인이나 지원을 받지 않습니다. Fallout 4의 상표와 게임 자산에 대한 권리는 각 권리자에게 있습니다.

THIS MATERIAL IS NOT MADE, GUARANTEED OR SUPPORTED BY THE PUBLISHER OF THE SOFTWARE OR ITS AFFILIATES.

설치 전에 세이브와 같은 이름의 F4SE 보조 저장 파일을 함께 백업하고 별도 세이브에서 먼저 시험해 주세요. 조준 중 카메라, 입력, 게임 속도를 바꾸는 DLL 모드입니다. 다른 모드와 충돌하거나 오류가 발생하면 입력 불능, 감속 잔류, 게임 종료, 저장 데이터 손상이 생길 수 있습니다. 실제 포격은 플레이어와 동료, 정착민에게도 피해를 줄 수 있습니다. 모든 환경에서 정상 작동을 보장하기는 어렵습니다. 문제가 반복되면 게임을 종료하고 모드를 비활성화한 뒤 정상 백업으로 돌아가세요.

기존 한국어 배포 조건

개인 사용, 개인 플레이를 위한 수정, 설정 변경과 개인용 무전 교체는 허용됩니다. 원본 모드를 필수로 요구하는 독립 애드온과 확장 모드, 별도 번역 패치는 원작자와 원본 링크를 명시하고 원본을 직접 내려받도록 안내하는 조건으로 배포할 수 있습니다. 원본 또는 수정본의 재배포, 모드팩 포함은 사전 허가가 필요합니다. 애드온에 원본 DLL이나 녹음을 동봉하거나 따로 추출해 배포하지 마세요.

이 문서는 공개 릴리스의 정책을 설명하며 WFS 소스 전체에 별도 오픈소스 라이선스를 부여하지 않습니다. 허용 범위 밖의 이용은 제작자에게 문의하세요. GitHub 약관상 공개 저장소 열람 및 포크 권리, 관련 법령과 제3자 라이선스는 별개입니다.

Compatibility Ports / 타 버전 포팅

Compatibility ports for other Fallout 4 runtime versions
may be developed and distributed without prior approval,
provided that the original author is credited and a link
to the original repository is included.

다른 Fallout 4 런타임 버전(OG, NG 등)과의 호환성을 위한
포팅 및 해당 포팅 버전의 배포는 사전 허가 없이 가능합니다.

단, 원작자 표시와 원본 저장소 링크 기재는 필수입니다.
기존 재배포 제한은 위 포팅 예외를 제외하고 유지됩니다.
원본 저장소 https://github.com/sgim2890-creator/Wasteland-Fire-Support
