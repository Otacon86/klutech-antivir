#!/usr/bin/env python3
"""Build KAV databases from local ClamAV CVD files."""

from contextlib import contextmanager
from datetime import date
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

if __package__:
    from .convert_ndb import convert_ndb_files
<<<<<<< HEAD
else:
    from convert_ndb import convert_ndb_files
=======
    from .filter_db import build_extended_database
else:
    from convert_ndb import convert_ndb_files
    from filter_db import build_extended_database
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)


ROOT = Path(__file__).resolve().parents[1]
CLAMAV_DIR = ROOT / "CLAMAV"
OUTPUT = ROOT / "virendb" / "KAVDB.DAT"
<<<<<<< HEAD
HDB_OUTPUT_DIR = ROOT / "virendb" / "HDB"
=======
EXTENDED_OUTPUT_DIR = ROOT / "KAVextended"
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)
MAX_DOS_SIGNATURES = 256


def find_clamav_tool(name: str) -> str:
    executable = shutil.which(name)
    if executable:
        return executable
    executable = shutil.which(name + ".exe")
    if executable:
        return executable

    roots = [
        os.environ.get("CLAMAV_HOME"),
        os.environ.get("ProgramFiles"),
        os.environ.get("ProgramFiles(x86)"),
        r"C:\ClamAV",
    ]
    for root in roots:
        if not root:
            continue
        candidates = [
            Path(root) / name,
            Path(root) / (name + ".exe"),
            Path(root) / "bin" / name,
            Path(root) / "bin" / (name + ".exe"),
            Path(root) / "ClamAV" / name,
            Path(root) / "ClamAV" / (name + ".exe"),
            Path(root) / "ClamAV" / "bin" / name,
            Path(root) / "ClamAV" / "bin" / (name + ".exe"),
        ]
        for candidate in candidates:
            if candidate.is_file():
                return str(candidate)
    raise RuntimeError(
        f"{name} was not found; install ClamAV and add its bin directory "
        "to PATH or set CLAMAV_HOME"
    )


def find_cvd_files() -> list:
    if not CLAMAV_DIR.is_dir():
        return []
    return sorted(
        (
            database
            for database in CLAMAV_DIR.iterdir()
            if database.is_file() and database.suffix.lower() == ".cvd"
        ),
        key=lambda database: database.name.lower(),
    )


@contextmanager
def unpack_cvd_files(sigtool: str, databases: list):
    with tempfile.TemporaryDirectory(prefix="kav-clamav-") as temporary_directory:
        temporary_root = Path(temporary_directory)
        ndb_files = []
        hdb_files = []
        for index, database in enumerate(databases, 1):
            unpacked = temporary_root / f"cvd{index:04d}"
            unpacked.mkdir()
            result = subprocess.run(
                [sigtool, f"--unpack={database}"],
                cwd=str(unpacked),
                check=False,
            )
            if result.returncode != 0:
                raise RuntimeError(
                    f"sigtool failed to unpack {database} "
                    f"(exit code {result.returncode})"
                )
            ndb_files.extend(sorted(unpacked.rglob("*.ndb")))
            hdb_files.extend(sorted(unpacked.rglob("*.hdb")))
        if not ndb_files and not hdb_files:
            raise RuntimeError(
                f"sigtool did not extract any .ndb or .hdb files from "
                f"{CLAMAV_DIR}"
            )
        yield ndb_files, hdb_files


<<<<<<< HEAD
def copy_hdb_files(sources: list) -> list:
    HDB_OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    copied = []
    with tempfile.TemporaryDirectory(
        prefix="staged-", dir=str(HDB_OUTPUT_DIR)
    ) as temporary_directory:
        staging = Path(temporary_directory)
        for index, source in enumerate(sorted(sources), 1):
            if index > 9999:
                raise RuntimeError("too many HDB files to name in 8.3 format")
            staged_file = staging / f"KAVH{index:04d}.HDB"
            shutil.copyfile(source, staged_file)
            copied.append(staged_file)

        for old_file in HDB_OUTPUT_DIR.glob("KAVH????.HDB"):
            old_file.unlink()
        published = []
        for staged_file in copied:
            destination = HDB_OUTPUT_DIR / staged_file.name
            staged_file.replace(destination)
            published.append(destination)
    return published


=======
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)
def main() -> int:
    if sys.version_info < (3, 8):
        raise RuntimeError("Python 3.8 or newer is required")
    ROOT.joinpath("virendb").mkdir(parents=True, exist_ok=True)
    CLAMAV_DIR.mkdir(parents=True, exist_ok=True)
    databases = find_cvd_files()
    if not databases:
        raise RuntimeError(
            f"No .cvd files found in {CLAMAV_DIR}. Copy main.cvd and/or "
            "daily.cvd (or another .cvd file) into that folder."
        )

    sigtool = find_clamav_tool("sigtool")
    print(f"Processing {len(databases)} local CVD file(s) from {CLAMAV_DIR}...")
    database_date = date.today().isoformat()
    with unpack_cvd_files(sigtool, databases) as (ndb_files, hdb_files):
<<<<<<< HEAD
        published_hdb_files = copy_hdb_files(hdb_files)
=======
        extended_hdb_count, extended_ndb_count = build_extended_database(
            ndb_files, hdb_files, EXTENDED_OUTPUT_DIR
        )
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)
        if ndb_files:
            converted, skipped = convert_ndb_files(
                ndb_files,
                OUTPUT,
                max_signatures=MAX_DOS_SIGNATURES,
                database_date=database_date,
            )
        else:
            converted, skipped = 0, 0
            print(f"No NDB files extracted; leaving {OUTPUT} unchanged.")
    print(
        f"Created {converted} signatures; skipped {skipped} unsupported "
        f"or over-limit rows."
    )
<<<<<<< HEAD
    print(f"Copied {len(published_hdb_files)} HDB file(s) to {HDB_OUTPUT_DIR}.")
=======
    print(
        f"Created {EXTENDED_OUTPUT_DIR} with {extended_hdb_count} HDB and "
        f"{extended_ndb_count} NDB source file(s); records are unfiltered."
    )
>>>>>>> 7137a16 (Add KAVextended workflow and update project files)
    print(f"Database date: {database_date}")
    print(f"Output: {OUTPUT}")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, UnicodeError, ValueError, RuntimeError) as error:
        print(f"Database update failed: {error}", file=sys.stderr)
        sys.exit(1)
