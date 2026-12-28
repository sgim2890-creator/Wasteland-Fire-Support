# WFS v5.0.1 dependency and notice register

## External software used at runtime

- [Fallout 4](https://store.steampowered.com/app/377160/Fallout_4/) — Bethesda Game Studios / Bethesda Softworks. Windows Steam 1.11.240.0 only. Proprietary [game EULA](https://store.steampowered.com/eula/377160_eula_0?eulaLang=english). The DLL uses engine functions and the user's installed Fallout4.esm form 000AE812. No original game archive, executable or model is supplied. The private WFS effect uses game form IDs and the model path from the installed game.
- [Fallout 4 Script Extender](https://f4se.silverlock.org/) 0.7.9 — Ian Patterson, Stephen Abel and Brendan Borthwick. WFS implements local declarations for the plugin ABI, messaging and serialization. See [PluginAPI.h](https://github.com/ianpatt/f4se/blob/master/f4se/PluginAPI.h) and [the authors' redistribution terms](https://github.com/ianpatt/f4se/blob/master/f4se_readme.txt). Obtain F4SE separately. No F4SE headers, runtime or modified distribution are supplied.
- [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327?tab=files) — Ryan (Fudgyduff). Required database version-1-11-240-0.bin. The file version is the compatibility key. A separate archive revision was not established. WFS validates 37 ID/RVA pairs against the local file. The source contains those constants, not the library database. The [file permissions](https://www.nexusmods.com/fallout4/mods/47327) do not grant general reupload rights.

## Actual build dependencies

- Microsoft Visual Studio Community 2022, MSVC v143 and Windows SDK. Versions in [BUILD.md](BUILD.md). Windows APIs use system import libraries user32, gdi32, shell32 and winmm, plus MSVC defaults including kernel32. The built DLL imports only these five system DLLs. dinput.h supplies types. No separate DirectInput runtime is bundled.
- /MT links release runtime code including LIBCMT, libcpmt, libvcruntime and libucrt. See the [VS license](https://visualstudio.microsoft.com/license-terms/vs2022-ga-community/), [redistribution list](https://learn.microsoft.com/en-us/visualstudio/releases/2022/redistribution), [CRT documentation](https://learn.microsoft.com/en-us/cpp/c-runtime-library/crt-library-features) and [Windows SDK](https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/). Microsoft's public [STL source](https://github.com/microsoft/STL/blob/main/LICENSE.txt) uses Apache-2.0 with LLVM exception. This repository contains neither compiler binaries nor their source trees.
- CMake 4.5.1 by Kitware and contributors, a [BSD-3-Clause build tool](https://cmake.org/licensing/). The source-only audio fixture runner uses the Python standard library. No copies of these tools are shipped.

## References used for development

No CommonLibF4 implementation, submodule, header include or linked CommonLibF4 target was identified in this build. The following repositories were consulted for interface, layout, event or runtime information. Reference revisions were not pinned by the original project. They are not versioned build prerequisites.

- [Ryan McKenzie's CommonLibF4](https://github.com/Ryan-rsm-McKenzie/CommonLibF4/blob/master/LICENSE), [alandtse's fork](https://github.com/alandtse/CommonLibF4/blob/master/LICENSE), [Zzyxz's CommonLibF4RD](https://github.com/Zzyxz/CommonLibF4RD/blob/main/LICENSE) and [brunocatani's CommonLibF4VR](https://github.com/brunocatani/CommonLibF4VR/blob/master/LICENSE). MIT, Copyright (c) 2019 ryan-rsm-mckenzie. The full notice is preserved in [NOTICE.txt](NOTICE.txt).
- [LucaDotGit/CommonLibF4](https://github.com/LucaDotGit/CommonLibF4), GPL-3.0-or-later with [specific exceptions](https://github.com/LucaDotGit/CommonLibF4/blob/main/EXCEPTIONS.md). Camera state, timer, input, scene graph and identifier references. Its [license](https://github.com/LucaDotGit/CommonLibF4/blob/main/LICENSE.md) is distinct from the MIT projects above. No permission to relicense that project is implied.

OpenAI Codex was used for code, testing and documentation. It is not a runtime dependency. Third-party terms remain with the respective rights holders. See [PERMISSIONS.md](PERMISSIONS.md) for WFS release terms.

## Runtime integrations

- [Prisma UI F4](https://www.nexusmods.com/fallout4/mods/105454?tab=files) by StarkMP, Fallout 4 port by NomadsReach. The source package includes the [modder API header](https://github.com/NomadsReach/framework-F4-Conversion/blob/main/src/PrismaUI_F4_API.h) unmodified, Git blob 81f641fa3470e547f4ca01641b8c3fc385aef4d2. The header explicitly permits copying for plugin development. Preserve the [Prisma UI license](sdk/PrismaUI-LICENSE.md). The framework, renderer and vendor SDKs are installed separately. WFS uses the V1 interface. No permission to distribute modified framework builds is implied.
- [Mod Configuration Menu](https://www.nexusmods.com/fallout4/mods/21497) for 1.11.240 (optional settings menu). The configuration files are WFS-authored. MCM binaries and scripts are not included.
- [Caprica](https://github.com/Orvid/Caprica) by Orvid and contributors was consulted for instruction names and format. No Caprica compiler or code is bundled. WFS builds its own quest bytecode and new records with bridge.py, world_quest.py and rocket_quest.py. The scripts refer to installed Fallout 4 forms and native methods.
- Python 3 and Node.js are external development tools. The authored build and validation scripts use standard libraries. Korean radio uses ElevenLabs synthetic speech. See [asset terms](ASSET_LICENSE.md) for the audio and the locally generated mesh. The mod ships no game archives, fonts, third-party renderer or UI framework binaries.

The project-specific terms in PERMISSIONS.md retain the credited runtime-port exception. No CommonLibF4 implementation was found linked in this build. The notice in NOTICE.txt concerns the MIT references only. For original credits and reference links see Credits.txt.

## Tactical Terminal

Blender and PyNifly are external authoring tools. Optional offline scripts also use Python scientific and media packages. No tool installation, skeleton or private reference input is shipped. No PIP-Pad, Fusion Map or Baka Disable POV Scroll package is required or included. WFS filters wheel events in selectionRC2.h. Input and scoring are local to WFS. See [asset provenance](ASSET_LICENSES.md).
