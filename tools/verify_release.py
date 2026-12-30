"""Check published files against the source checkout without installing them."""
from pathlib import Path
from zipfile import ZipFile
import hashlib
import io
import json
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FOLDERS = {
    "kh02.apworld": "worlds",
    "kh02-steam-mod.zip": "mods/steam",
    "KH02-Epic-Mod.zip": "mods/epic",
    "kh02-poptracker-0.4.14.zip": "poptracker/kh02-ap",
}


def check_contents(archive, folder):
    names = archive.namelist()
    if len(set(n.casefold() for n in names)) != len(names):
        raise ValueError("Duplicate archive member")
    for name in names:
        if name.endswith("/"):
            continue
        data = archive.read(name)
        if name == "kh02/client-payload.zip":
            with ZipFile(io.BytesIO(data)) as inner:
                check_contents(inner, ROOT / "payload")
        elif not name.lower().endswith((".dll", ".pak", ".pyd")):
            if (folder / name).read_bytes() != data:
                raise ValueError(f"Source mismatch in {folder / name}")
        if name.endswith(".py"):
            compile(data, name, "exec")
        if name.endswith(".json"):
            json.loads(data.decode("utf-8-sig"))


def main():
    delivery = Path(sys.argv[1]).resolve()
    hashes = json.loads((ROOT / "tools/release-files.json").read_text())
    for name, expected in hashes.items():
        file = delivery / name
        if hashlib.sha256(file.read_bytes()).hexdigest() != expected:
            raise ValueError(f"Changed release file: {name}")
        if name in FOLDERS:
            with ZipFile(file) as archive:
                check_contents(archive, ROOT / FOLDERS[name])
        elif file.read_bytes() != (ROOT / name).read_bytes():
            raise ValueError(name)
    subprocess.run([sys.executable, "-B", str(ROOT / "tools/check_mods.py"), str(delivery)], check=True)
    print("PASS release hashes, source correspondence, Python compilation and JSON")


if __name__ == "__main__":
    main()
