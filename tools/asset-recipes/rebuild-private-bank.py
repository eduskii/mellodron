#!/usr/bin/env python3
"""Regenerate the exact private v1.0.1 bank from lawfully obtained local inputs."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

EXPECTED = "e6e75a82b1e0cfe1fba3ca59461ddf81667711470114f6b099b9be50772fbe0d"
FMEL = "cb21b680568a1239c0705c5e6b33730241c50d97"

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fmel", type=Path, required=True, help="Local FMEL-1 v1.3 checkout with its original bank")
    parser.add_argument("--violins", type=Path, required=True, help="Local MkII Violins WAV directory")
    parser.add_argument("--flute", type=Path, required=True, help="Local MkII Flute WAV directory with all 35 notes")
    parser.add_argument("--output", type=Path, required=True, help="New output file")
    args = parser.parse_args()
    if args.output.exists():
        parser.error("choose a new output file")
    head = subprocess.check_output(["git", "-C", str(args.fmel), "rev-parse", "HEAD"], text=True).strip()
    if head != FMEL:
        parser.error(f"FMEL-1 must be at {FMEL}")
    recipes = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="mellodron-bank-") as folder:
        root = Path(folder)
        scripts = root / "scripts"
        scripts.mkdir()
        (root / "references").mkdir()
        (root / "references/fmel-1").symlink_to(args.fmel.resolve(), target_is_directory=True)
        for rel in ("mello-dron", "mello-dron-v0.2", "mello-dron-v0.8"):
            (root / rel / "firmware/gen").mkdir(parents=True)
        shutil.copyfile(recipes / "prepare-banks-original.py", scripts / "prepare_banks.py")
        shutil.copyfile(recipes / "compact-v02-checkpoints.py", scripts / "compact-v02-checkpoints.py")
        variant = root / "utilities/recipes/private/flute-variants.py"
        variant.parent.mkdir(parents=True)
        shutil.copyfile(recipes / "prepare-flute-b-original.py", variant)
        subprocess.run([sys.executable, str(scripts / "prepare_banks.py"), str(args.violins.resolve())], check=True)
        subprocess.run([sys.executable, str(scripts / "compact-v02-checkpoints.py")], check=True)
        shutil.copyfile(root / "mello-dron-v0.2/firmware/gen/mel_tapes.h", root / "mello-dron-v0.8/firmware/gen/mel_tapes.h")
        subprocess.run([sys.executable, str(variant), str(args.flute.resolve()), str(root / "result")], check=True)
        data = (root / "result/B/mel_tapes.h").read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        if digest != EXPECTED:
            raise SystemExit(f"Generated bank SHA-256 differs: {digest}")
        with args.output.open("xb") as output:
            output.write(data)
        print(f"Verified private bank SHA-256: {digest}")

if __name__ == "__main__":
    main()
