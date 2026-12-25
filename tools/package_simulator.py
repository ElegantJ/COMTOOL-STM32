"""Package a tested Windows build with the UI license notices and a quick start."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build-check"
EXE = OUT / "ui-host/COMTOOL-Simulator.exe"
ARCHIVE = OUT / "COMTOOL-Simulator-Windows-x64.zip"
NOTICES = [
    "THIRD_PARTY.md",
    "Middlewares/LVGL/LICENCE.txt",
    "Middlewares/LVGL/Montserrat-OFL.txt",
    "Middlewares/LVGL/Font-Awesome-LICENSE.txt",
    "Core/UI/fonts/OFL.txt",
    "Core/UI/fonts/NOTICE.txt",
    "Core/UI/fonts/manifest.json",
]
if (ROOT / "LICENSE").is_file():
    NOTICES.append("LICENSE")

subprocess.run([EXE, "--test"], check=True, timeout=30)
with ZipFile(ARCHIVE, "w", ZIP_DEFLATED) as z:
    z.write(EXE, EXE.name)
    z.write(ROOT / "simulator/START.txt", "START.txt")
    for relative in NOTICES:
        z.write(ROOT / relative, relative)
with ZipFile(ARCHIVE) as z:
    if z.testzip() is not None:
        raise SystemExit("Archive integrity check failed")
print(ARCHIVE)
