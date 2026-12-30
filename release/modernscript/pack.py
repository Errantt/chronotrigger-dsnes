"""pack.py PACKED DIST NAME: the two folders as downloads, with the bits that let Linux run the programs, and their SHA-256."""
import hashlib, sys, tarfile, zipfile
from pathlib import Path

packed, dist, name = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]


def files(top): return sorted(p for p in top.rglob("*") if p.is_file())


def entry(info):
    info.uid = info.gid = 0; info.uname = info.gname = "root"
    info.mode = 0o755 if info.isdir() or info.name.endswith((".sh", "/chronotrigger")) else 0o644
    return info


with zipfile.ZipFile(dist / f"{name}-Windows.zip", "w", zipfile.ZIP_DEFLATED) as z:
    for p in files(packed / "windows"): z.write(p, p.relative_to(packed / "windows").as_posix())
with tarfile.open(dist / f"{name}-Linux-x86_64.tar.gz", "w:gz", format=tarfile.GNU_FORMAT) as t:
    for p in sorted((packed / "linux").iterdir()): t.add(p, p.name, filter=entry)
for p in files(dist): print(hashlib.sha256(p.read_bytes()).hexdigest(), p.name, f"{p.stat().st_size / 1e6:.1f} MB")
