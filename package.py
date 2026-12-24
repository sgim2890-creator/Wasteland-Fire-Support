"""Assemble a Data-relative MO2 archive with an explicit file list."""
import argparse
import hashlib
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parent
NAME = "WastelandFireSupport"
VERSION = "3.5.2"
MCM = f"MCM/Config/{NAME}/"
SOUND = f"Sound/FX/{NAME}/"
EFFECTS = ("ScanPing ConfirmTone Wind Motor Blast Burst Spin StopGun Report "
           "Ringing CannonFX Thrust").split()
DOCS = ("README.md README_KR.txt CHANGELOG.md BUILD.md VALIDATION.md Credits.txt "
        "PERMISSIONS.md THIRD_PARTY.md NOTICE.txt ASSET_LICENSE.md "
        "Disclaimer_KR.txt Disclaimer_EN.txt").split()
QUEST_FILES = ("WFS_Support.esp", "Seq/WFS_Support.seq", "Scripts/WFSWorkshopCheck.pex",
               "Scripts/WFSWorld.pex", "Scripts/WFSRocket.pex")


def generated():
    """Recreate the light plugin, its SEQ and three scripts away from the checkout."""
    with TemporaryDirectory(prefix="wfs-") as tmp:
        work = Path(tmp)
        for script in ("bridge", "world_quest", "rocket_quest", "verify_bridge",
                       "verify_world", "verify_rocket"):
            shutil.copyfile(ROOT / (script + ".py"), work / (script + ".py"))
        (work / MCM).mkdir(parents=True)
        for item in ("config.json", "settings.ini"):
            shutil.copyfile(ROOT / MCM / item, work / MCM / item)
        for script in ("bridge", "verify_world", "verify_rocket"):
            subprocess.run([sys.executable, "-B", "-X", "utf8", script + ".py"],
                           cwd=work, check=True)
        if (work / "channel_ids.h").read_text("utf8") != (ROOT / "channel_ids.h").read_text("utf8"):
            raise ValueError("Channel definitions differ from the DLL header")
        return {name: (work / Path(name).name).read_bytes() for name in QUEST_FILES}


def collect(dll, audio):
    files = generated()
    binary = dll.read_bytes()
    if (b"F4SEPlugin_Version" not in binary or b"F4SEPlugin_Load" not in binary or
            (VERSION + ".0").encode("utf-16le") not in binary):
        raise ValueError("Unexpected plugin or version")
    files[f"F4SE/Plugins/{NAME}.dll"] = binary
    files[f"F4SE/Plugins/{NAME}.ini"] = (ROOT / (NAME + ".ini")).read_bytes()
    files[f"PrismaUI_F4/views/{NAME}/index.html"] = (ROOT / "index.html").read_bytes()
    for name in ("settings.ini", "config.json"):
        files[MCM + name] = (ROOT / MCM / name).read_bytes()
    for name in DOCS + ["sdk/PrismaUI-LICENSE.md"]:
        files[f"Docs/{NAME}/" + name] = (ROOT / name).read_bytes()
    files[SOUND + "Audio.txt"] = (ROOT / "Audio.txt").read_bytes()
    for name in EFFECTS:
        files[SOUND + name + ".wav"] = (audio / (name + ".wav")).read_bytes()
    cues = (ROOT / "voices.txt").read_bytes()
    files[SOUND + "Voices/events.txt"] = cues
    lines = cues.decode("utf8").splitlines()
    if len(lines) != 25:
        raise ValueError("Unexpected dialogue count")
    for line in lines:
        name, _, caption = line.split(maxsplit=2)
        if not re.fullmatch(r"[A-Za-z_]+_[0-9]{2}\.wav", name):
            raise ValueError("Invalid cue name")
        for prefix in ("Voices/", "Voices/Dry/"):
            for item in (name, name[:-4] + ".txt"):
                data = (audio / prefix / item).read_bytes()
                if item.endswith(".txt") and data.decode("utf-8-sig").strip() != caption:
                    raise ValueError("Mismatched caption for " + name)
                files[SOUND + prefix + item] = data
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dll", type=Path, default=ROOT / f"build/Release/{NAME}.dll")
    parser.add_argument("--audio", type=Path, required=True,
                        help="Authorized local Sound/FX/WastelandFireSupport directory")
    parser.add_argument("--out", type=Path, default=ROOT / "dist" / f"{NAME}-v{VERSION}-AE-MO2-KR.zip")
    args = parser.parse_args()
    entries = collect(args.dll, args.audio)
    if len({n.casefold() for n in entries}) != len(entries):
        raise ValueError("Case-insensitive name conflict")
    args.out.parent.mkdir(exist_ok=True, parents=True)
    with ZipFile(args.out, "x") as z:
        for path, data in sorted(entries.items()):
            info = ZipInfo(path, date_time=(2026, 12, 24, 0, 0, 0))
            info.compress_type = ZIP_DEFLATED
            info.create_system = 0
            info.external_attr = 32
            z.writestr(info, data)
    with ZipFile(args.out) as z:
        if z.namelist() != sorted(entries) or z.testzip() or any(
                z.read(n) != data for n, data in entries.items()):
            raise ValueError("Archive verification failed")
    print(hashlib.sha256(args.out.read_bytes()).hexdigest(), args.out.name)


if __name__ == "__main__":
    main()
