"""Check the case-sensitive paths used by Keil, the release docs and the host build."""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
project = root / "MDK-ARM/COMTOOL.uvprojx"
errors = []


def check(base, relative):
    path = (base / relative.replace("\\", "/")).resolve()
    if not path.is_relative_to(root) or not path.exists():
        errors.append(f"Missing or external: {relative}")
        return
    current = root
    for name in path.relative_to(root).parts:
        if name not in {p.name for p in current.iterdir()}:
            errors.append(f"Incorrect case: {relative}")
            break
        current /= name


xml = ET.parse(project)
files = xml.findall(".//Groups/Group/Files/File/FilePath")
for item in files:
    check(project.parent, item.text)
for entry in xml.findtext(".//Cads/VariousControls/IncludePath").split(";"):
    check(project.parent, entry)
docs = list(root.glob("*.md")) + list((root / "docs").rglob("*.md"))
for doc in docs:
    text = doc.read_text(encoding="utf-8")
    links = re.findall(r"\]\(([^)]+)\)", text)
    links += re.findall(r'<(?:a|img)\b[^>]*?\b(?:href|src)=["\x27]([^"\x27]+)["\x27]', text)
    for target in links:
        if not target.startswith(("https://", "http://", "#")):
            check(doc.parent, target.split("#")[0])
if errors:
    raise SystemExit("\n".join(sorted(set(errors))))
print(f"PASS: {len(files)} Keil paths and links in {len(docs)} documents")
