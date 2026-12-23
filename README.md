# Wasteland Fire Support v0.2.0 Stable

[한국어 설치 및 조작](README_KR.txt) · [Changes](CHANGELOG.md) · [Build](BUILD.md) · [Terms](PERMISSIONS.md)

Call artillery from an overhead view, scan for hostiles and distribute a salvo over up to eight coordinates. Korean radio audio and subtitles accompany the mission. This public update follows [v0.1.11](https://github.com/sgim2890-creator/Wasteland-Fire-Support/releases/tag/v0.1.11). Local development builds used other numbers. Use **WastelandFireSupport-v0.2.0-Stable-AE-MO2-KR.zip** from Releases. GitHub's automatic source archives omit the DLL and recordings.

## Updating from v0.1.11

Finish any strike, exit the game and back up the save pair. Disable the old mod and install the entire new archive separately. Start with its defaults and transfer any custom values individually. Keep only one WFS active. The co-save ID, record version and layout for charges and cooldown are unchanged. Test on a copy because the update introduces a quest. To roll back, restore the old mod and pre-update save pair.

**Input change** — left click now queues a point. Press Enter to fire. Use Y to cancel. Right click removes a point before confirmation. ESC does not cancel targeting.

## 한국어 빠른 안내

게임 종료 후 .fos와 같은 이름의 .f4se를 함께 백업하세요. Steam 1.11.240.0과 F4SE 0.7.9, 해당 버전 Address Library가 필요합니다. 구버전을 끄고 MO2에 Stable 설치 ZIP을 추가한 뒤 WFS_Support.esp를 활성화하세요. 전술 HUD는 Prisma UI F4, 설정 메뉴는 MCM을 사용합니다.

야외에서 H로 시작해 WASD와 마우스로 조준하고 휠로 높이를 조절합니다. R로 탐지하고 좌클릭으로 지점을 추가합니다. 우클릭은 마지막 지점 삭제, Enter는 실탄 발사 확정, Y는 취소입니다. 확정 후 관전을 종료해도 포격은 계속됩니다. 긴급 복구는 End입니다. 첫 시험에서는 INI의 [WFS] 아래에 DryRun=1을 설정하세요.

## Installation

Back up the save and matching F4SE co-save. Use Fallout 4 Steam for Windows x64 **1.11.240.0**, [F4SE 0.7.9](https://f4se.silverlock.org/) and [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327) with version-1-11-240-0.bin. Install [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454) for the tactical overlay and [MCM](https://www.nexusmods.com/fallout4/mods/21497) for settings. Use versions matching this game runtime. Other runtimes require a port.

Install the MO2 archive as a separate mod, enable WFS_Support.esp (light flag), then start f4se_loader.exe through MO2. Keep existing MCM Settings overrides and your optional Scan.wav. The MO2 archive contains the DLL, quest, effects, UI and four Korean radio recordings. See BUILD.md in the repository for build instructions.

## Default controls

| Action | Key |
| --- | --- |
| Request outdoors | H |
| Pan, accelerate, change height | WASD or mouse, Shift, wheel or Page Up / Down |
| Scan hostiles within 50 m of aim | R |
| Add a point, undo last | Left click, right click |
| Approve all points | Enter |
| Cancel before approval | Y |
| Leave spectator view while firing continues | Y or right click |
| Emergency restore, abort remaining shots | End |

Choose up to eight points within 60 real seconds. Repeated positions are allowed. Eight shells cycle through the selected points in order. The first shell at each point aims at its center. Later shells disperse within 15 m by default. Scan markers last ten seconds with a five-second cooldown.

**Live fire is enabled by default.** Allies and the player can take damage. For simulation set DryRun=1 under [WFS] in F4SE/Plugins/WastelandFireSupport.ini while the game is closed. Default unlimited mode has no battery requirement. With the Minutemen option enabled, each request checks for vanilla artillery at an owned settlement. The plugin does not issue a vanilla strike or change vanilla artillery records.

MCM changes apply while idle. The MCM settings file is MCM/Settings/WastelandFireSupport.ini. Four keys can be changed. Duplicate bindings fall back to defaults. Game volume controls native explosions. The WFS effect volume affects local cues. Avoid competing free cameras, time controllers and hotkey assignments. ESC is not a tactical exit key.

## Known limits

Only loaded terrain and compatible collision surfaces can be targeted. Without a ready Prisma view the fallback overlay has limited markers. Verify XP attribution, perks, camera return, audio, save transitions and HUD alignment with your own load order. This release candidate has automated checks only.

See README_KR.txt for Korean instructions, Credits.txt and THIRD_PARTY.md for acknowledgments, and PERMISSIONS.md for distribution and compatibility ports. For removal finish the mission, quit and disable WFS. Restore the pre-install save to avoid residual quest data.

Unofficial fan work by sgim2890-creator. The author designed and playtested the mod, provided feedback and recorded the four lines. OpenAI Codex generated substantial portions of the implementation and tests and helped with debugging and documentation. Conflicts, crashes and save damage are possible. This material is not affiliated with Bethesda or its affiliates.

THIS MATERIAL IS NOT MADE, GUARANTEED OR SUPPORTED BY THE PUBLISHER OF THE SOFTWARE OR ITS AFFILIATES.
