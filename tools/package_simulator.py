"""Package a tested Windows build with the UI license notices and a quick start."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build-check"
EXE = OUT / "ui-host/COMTOOL-Simulator.exe"
ARCHIVE = OUT / "COMTOOL-Simulator-Windows-x64.zip"
NOTICES = [
    "LICENSE",
    "THIRD_PARTY.md",
    "Middlewares/LVGL/LICENCE.txt",
    "Middlewares/LVGL/Montserrat-OFL.txt",
    "Middlewares/LVGL/Font-Awesome-LICENSE.txt",
    "Core/UI/fonts/OFL.txt",
    "Core/UI/fonts/NOTICE.txt",
    "Core/UI/fonts/manifest.json",
]
with ZipFile(ARCHIVE, "w", ZIP_DEFLATED) as z:
    z.write(EXE, EXE.name)
    z.write(ROOT / "simulator/START.txt", "START.txt")
    for relative in NOTICES:
        z.write(ROOT / relative, relative)
with ZipFile(ARCHIVE) as z, TemporaryDirectory() as tmp:
    if z.testzip() is not None:
        raise SystemExit("Archive integrity check failed")
    for path in NOTICES:
        if z.read(path) != (ROOT / path).read_bytes():
            raise SystemExit(f"Notice mismatch: {path}")
    # A standalone launch must work away from the source tree.
    z.extractall(tmp)
    subprocess.run([Path(tmp) / EXE.name, "--test"], cwd=tmp, check=True, timeout=30)
checksum = sha256(ARCHIVE.read_bytes()).hexdigest()
(OUT / "SHA256SUMS.txt").write_bytes(f"{checksum}  {ARCHIVE.name}\n".encode("ascii"))
print(ARCHIVE)
