# Wasteland Fire Support v5.0.0 · Tactical Terminal

[Download latest stable release](https://github.com/sgim2890-creator/Wasteland-Fire-Support/releases/latest) · [한국어](README_KO.md) · [Changes](CHANGELOG.md)

Choose **Wasteland-Fire-Support-v5.0.0.zip** under Assets on the v5.0.0 release. GitHub's Source code archives are for developers. Check the version shown before installing.

Call artillery, direct a Vertibird formation or operate a gunship over the Commonwealth. A handheld Tactical Terminal connects first-person hand movements, weapon holstering and drawing, a live display, control sounds and Korean radio. You can keep moving during the call.

## Installation order and downloads

Use **Steam Fallout 4 1.11.240.0 on Windows x64**. Install in this order. Dependencies are separate downloads.

| Order | Component | Requirement and verified version |
| --- | --- | --- |
| 1 | [F4SE](https://f4se.silverlock.org/) | **Required.** Use build 0.7.9 for this runtime. Install the loader in the game folder as directed by F4SE. WFS requires messaging and serialization. |
| 2 | [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327?tab=files) | **Required.** Enable the 1.11.240 database in MO2. WFS checks 43 entries in F4SE/Plugins/version-1-11-240-0.bin at load. |
| 3 | [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454?tab=files) | **Required for the HUD, PDA display and full support controls.** Install the full framework in MO2. WFS requests API V1. The reference archive is labeled 2.2.1.4 and the running plugin reports 2.2.0.0. No numeric minimum for Prisma is enforced. |
| 4 | [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497?tab=files) | **Optional, recommended** for in-game settings. Use the 1.11.240 file. The menu declares minMcmVersion 2. Without MCM, WFS reads any existing overrides or uses defaults. |
| 5 | Wasteland Fire Support | Install the MO2 archive. WCB is optional and only needed for WCB integration. All three WFS plugins have Fallout4.esm as their sole master. Launch through F4SE. |

Other game versions are unverified. Install these components before following the upgrade checklist below.

1. Back up your save, F4SE co-save, profile, old mod and settings while support is idle.
2. In MO2 install the archive as a separate mod. Disable previous WFS versions and patches. Avoid merging files. Enable WFS_Support.esp, WFS_Terminal.esp and WFS_Free.esp. Launch f4se_loader through MO2.
3. For upgrades, back up and move aside MCM/Settings/WastelandFireSupport.ini in the winning mod or Overwrite. Start with clean defaults, then reapply preferences including the H binding. Test a copied save first. No mandatory new game is known. Migration of every previous save or balance is unverified. To roll back, restore the old mod, settings, load order and matching save pair.

## In the field

Tap **H** for the current selection. Hold H (250 ms), scroll to select and release to call. Right-click or Esc cancels selection. WFS suppresses camera wheel input during selection. In the overhead view use WASD, the mouse and wheel for movement and zoom, R to scan, Y to exit and End for emergency recovery.

| Support | Operation | Points / cooldown / ticket cap |
| --- | --- | --- |
| Artillery | Place 1–8 targets with left click, undo with right click and confirm with Enter. Follow the first shell or observe the barrage. | 500 / 30 s / 1 |
| Vertibird | Aim the strafing run. Shift + wheel rotates, Ctrl + wheel adjusts length. Confirm with left click or Enter. | 900 / 60 s / 1 |
| Gunship | Space skips the entry film. Aim the 33 mm cannon, fire with left click and cycle optics with V, including grayscale night vision. Watch for reinforcements. | 2200 / 120 s / 1 |

## Standalone HUD and MCM

Free calls are the default. Alternatives are cooldown only, spend points, earn separate streak tickets, points plus cooldown, and optional WCB integration. Kill scoring starts enabled (100, headshot bonus 50, legendary bonus 150). Bonuses depend on hit and enemy identification. Disable scoring in free mode if preferred. Scores, tickets and remaining cooldowns use F4SE save data. Keep the co-save.

The Korean MCM controls the call key and hold time, scoring, each support's values, HUD position, size, opacity, score popups, PDA animation, radio and control audio, entry film and shell tracking.

**WCB is optional.** A legacy WCB without WCB_CoexistV1 takes over selection, HUD and accounting. Local settings may be inactive. WCB mode falls back to free calls when WCB is absent. Use WFS alone for the standalone experience. Other camera or hotkey mods can interfere. If no HUD appears, check Prisma, file conflicts and F4SE logs. If the camera sticks, press End and reload the backed-up save if necessary. Unsafe or unloaded targets may reject fire.

[Build](BUILD.md) · [Test coverage](VALIDATION.md) · [Permissions](PERMISSIONS.md) · [Media](ASSET_LICENSES.md) · [Credits](CREDITS.md) · [Disclaimer](Disclaimer_EN.txt)

Unofficial fan mod by sgim2890-creator, unaffiliated with Bethesda. Game and dependencies belong to their owners. AI-assisted development and synthetic voices. Compatibility varies. The [MIT notice](NOTICE.txt) and its warranty disclaimer apply to the credited reference material.
