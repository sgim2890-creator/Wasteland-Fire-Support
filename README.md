# Wasteland Fire Support v5.0.1 · Tactical Terminal

[Download latest stable release](https://github.com/sgim2890-creator/Wasteland-Fire-Support/releases/latest) · [한국어](README_KO.md) · [Changes](CHANGELOG.md)

Fixes aborted support calls. WFS owns H, the selection wheel, its HUD and scoring even with WCB installed. Avoid overlapping bindings. Disable older builds and install this archive alone.

**[Download full MO2 installer](https://github.com/sgim2890-creator/Wasteland-Fire-Support/releases/download/v5.0.1/Wasteland-Fire-Support-v5.0.1.zip)** · DLL 5.0.1.2 (PDA-R3)

Choose **Wasteland-Fire-Support-v5.0.1.zip** under Assets on the v5.0.1 release. GitHub's Source code archives are for developers. Check the version shown before installing.

Call artillery, direct a Vertibird formation or operate a gunship over the Commonwealth. A handheld Tactical Terminal connects first-person hand movements, weapon holstering and drawing, a live display, control sounds and Korean radio. You can keep moving during the call.

## Installation order and downloads

Use **Steam Fallout 4 1.11.240.0 on Windows x64**. Install in this order. Dependencies are separate downloads.

| Order | Component | Requirement and verified version |
| --- | --- | --- |
| 1 | [F4SE](https://f4se.silverlock.org/) | **Required.** Use build 0.7.9 for this runtime. Install the loader in the game folder as directed by F4SE. WFS requires messaging and serialization. |
| 2 | [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327?tab=files) | **Required.** Enable the 1.11.240 database in MO2. WFS checks 44 entries in F4SE/Plugins/version-1-11-240-0.bin at load. |
| 3 | [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454?tab=files) | **Required for the HUD, PDA display and full support controls.** Install the full framework in MO2. WFS requests API V1. The reference archive is labeled 2.2.1.4 and the running plugin reports 2.2.0.0. No numeric minimum for Prisma is enforced. |
| 4 | [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497?tab=files) | **Optional, recommended** for in-game settings. Use the 1.11.240 file. The menu declares minMcmVersion 2. Without MCM, WFS reads any existing overrides or uses defaults. |
| 5 | Wasteland Fire Support | Install with MO2. Fallout4.esm is the sole master. |

Other game versions are unverified. Install these components before following the upgrade checklist below.

1. Back up your save, F4SE co-save, profile, old mod and settings while support is idle.
2. In MO2 install the archive as a separate mod. Disable previous WFS versions and patches. Avoid merging files. Enable WFS_Support.esp, WFS_Terminal.esp and WFS_Free.esp. Launch f4se_loader through MO2.
3. Back up and retain MCM/Settings/WastelandFireSupport.ini. Test a copy of the save with its F4SE co-save. Retired mode 5 maps to free local calls. Select mode 0 to enable the score switch again.

## In the field

Tap **H** for the current selection. Hold H (250 ms), scroll to select and release to call. Right-click or Esc cancels selection. WFS suppresses camera wheel input during selection. In the overhead view use WASD, the mouse and wheel for movement and zoom, R to scan, Y to exit and End for emergency recovery.

| Support | Operation | Points / cooldown / ticket cap |
| --- | --- | --- |
| Artillery | Place 1–8 targets with left click, undo with right click and confirm with Enter. Follow the first shell or observe the barrage. | 500 / 30 s / 1 |
| Vertibird | Aim the strafing run. Shift + wheel rotates, Ctrl + wheel adjusts length. Confirm with left click or Enter. | 900 / 60 s / 1 |
| Gunship | Space skips the entry film. Aim the 33 mm cannon, fire with left click and cycle optics with V, including grayscale night vision. Watch for reinforcements. | 2200 / 120 s / 1 |

## Standalone HUD and MCM

Scoring defaults to off. Off skips costs and ticket checks while retaining selected cooldowns. On charges points even in default mode, or consumes a local ticket in mode 3. Check this setting after upgrading.

The Korean MCM controls the call key and hold time, scoring, each support's values, HUD position, size, opacity, score popups, PDA animation, radio and control audio, entry film and shell tracking.

WFS owns its input and accounting. An unreadable equipment snapshot skips the PDA presentation. Press End for camera recovery.

[Build](BUILD.md) · [Test coverage](VALIDATION.md) · [Permissions](PERMISSIONS.md) · [Media](ASSET_LICENSES.md) · [Credits](CREDITS.md) · [Disclaimer](Disclaimer_EN.txt)

Unofficial fan mod by sgim2890-creator, unaffiliated with Bethesda. Game and dependencies belong to their owners. AI-assisted development and synthetic voices. Compatibility varies. The [MIT notice](NOTICE.txt) and its warranty disclaimer apply to the credited reference material.
