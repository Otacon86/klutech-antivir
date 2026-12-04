#!/usr/bin/env python3
"""Copy HDB files and retain only NDB TargetType 0/1 entries."""

import argparse
from pathlib import Path
import shutil
import sys
from typing import Tuple


def filter_ndb(source: Path, destination: Path) -> Tuple[int, int]:
    kept = 0
    skipped = 0
    destination.parent.mkdir(parents=True, exist_ok=True)
    with source.open("r", encoding="ascii", errors="strict", newline="") as src:
        with destination.open("w", encoding="ascii", newline="") as dst:
            for number, line in enumerate(src, 1):
                stripped = line.rstrip("\r\n")
                if not stripped or stripped.startswith("#"):
                    dst.write(line)
                    continue
                fields = stripped.split(":", 3)
                if len(fields) < 4:
                    raise ValueError(f"{source}:{number}: malformed NDB row")
                try:
                    target = int(fields[1], 10)
                except ValueError as exc:
                    raise ValueError(
                        f"{source}:{number}: invalid TargetType"
                    ) from exc
                if target in (0, 1):
                    dst.write(line)
                    kept += 1
                else:
                    skipped += 1
    return kept, skipped


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input_dir", type=Path)
    parser.add_argument("output_dir", type=Path)
    args = parser.parse_args()
    source_root = args.input_dir.resolve()
    output_root = args.output_dir.resolve()
    if not source_root.is_dir():
        parser.error(f"input directory does not exist: {source_root}")
    if source_root == output_root or source_root in output_root.parents:
        parser.error("output directory must be outside the input directory")

    ndb_kept = 0
    ndb_skipped = 0
    hdb_copied = 0
    for source in sorted(source_root.rglob("*")):
        if not source.is_file():
            continue
        suffix = source.suffix.lower()
        if suffix not in (".hdb", ".ndb"):
            continue
        destination = output_root / source.relative_to(source_root)
        if suffix == ".hdb":
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, destination)
            hdb_copied += 1
        else:
            kept, skipped = filter_ndb(source, destination)
            ndb_kept += kept
            ndb_skipped += skipped
    print(
        f"Copied {hdb_copied} HDB files; kept {ndb_kept} NDB rows; "
        f"skipped {ndb_skipped} NDB rows."
    )
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, UnicodeError, ValueError) as error:
        print(error, file=sys.stderr)
        sys.exit(1)
