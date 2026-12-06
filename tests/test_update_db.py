from contextlib import ExitStack
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

from tools import update_db


class UpdateDatabaseTests(unittest.TestCase):
    def test_builds_compact_and_extended_databases_from_local_cvd_files(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            clamav_dir = root / "CLAMAV"
            clamav_dir.mkdir()
            (clamav_dir / "main.cvd").write_bytes(b"main")
            (clamav_dir / "extra.CVD").write_bytes(b"extra")
            virendb_dir = root / "VIRENDB"
            virendb_dir.mkdir()
            (virendb_dir / "KAVDB.DAT").write_text(
                "legacy=41\n", encoding="ascii"
            )
            commands = []

            def fake_run(arguments, cwd=None, check=False):
                self.assertEqual(arguments[0], "sigtool")
                commands.append(arguments)
                cvd_name = Path(arguments[1].split("=", 1)[1]).name.lower()
                if cvd_name == "main.cvd":
                    Path(cwd, "main.ndb").write_text(
                        "Main.Test:0:*:414243\n",
                        encoding="ascii",
                    )
                    Path(cwd, "main.hdb").write_text(
                        "a" * 32 + ":5:Main.HDB\n",
                        encoding="ascii",
                    )
                else:
                    Path(cwd, "extra.ndb").write_text(
                        "Extra.Test:0:*:444546\n"
                        "PE.Test:1:*:474849\n",
                        encoding="ascii",
                    )
                    Path(cwd, "extra.hdb").write_text(
                        "b" * 32 + ":6:Extra.HDB\n",
                        encoding="ascii",
                    )
                return SimpleNamespace(returncode=0)

            with ExitStack() as stack:
                stack.enter_context(mock.patch.object(update_db, "ROOT", root))
                stack.enter_context(
                    mock.patch.object(
                        update_db, "CLAMAV_DIR", clamav_dir
                    )
                )
                stack.enter_context(
                    mock.patch.object(
                        update_db,
                        "VIRENDB_DIR",
                        virendb_dir,
                    )
                )
                stack.enter_context(
                    mock.patch.object(
                        update_db,
                        "find_clamav_tool",
                        side_effect=lambda name: name,
                    )
                )
                stack.enter_context(
                    mock.patch.object(
                        update_db.subprocess, "run", side_effect=fake_run
                    )
                )
                self.assertEqual(update_db.main(), 0)

            dos_output = virendb_dir / "KAVDOS.DAT"
            mini_output = virendb_dir / "KAVWMINI.DAT"
            output_text = dos_output.read_text(encoding="ascii")
            self.assertTrue(output_text.startswith("# DATE="))
            self.assertIn("Main.Test=414243\n", output_text)
            self.assertIn("Extra.Test=444546\n", output_text)
            self.assertNotIn("PE.Test", output_text)
            self.assertEqual(mini_output.read_bytes(), dos_output.read_bytes())
            self.assertEqual(len(commands), 2)
            self.assertEqual(
                (virendb_dir / "KAVEXT.NDB").read_text(
                    encoding="ascii"
                ),
                "Extra.Test:0:*:444546\n"
                "PE.Test:1:*:474849\n"
                "Main.Test:0:*:414243\n",
            )
            self.assertEqual(
                (virendb_dir / "KAVEXT.HDB").read_text(
                    encoding="ascii"
                ),
                "b" * 32 + ":6:Extra.HDB\n"
                + "a" * 32 + ":5:Main.HDB\n",
            )
            self.assertLessEqual(
                len((virendb_dir / "KAVEXT.NDB").stem), 8
            )
            self.assertFalse((virendb_dir / "KAVDB.DAT").exists())
            self.assertEqual(
                {path.name for path in virendb_dir.iterdir()},
                {"KAVEXT.HDB", "KAVEXT.NDB", "KAVDOS.DAT", "KAVWMINI.DAT"},
            )

    def test_reports_when_local_cvd_directory_is_empty(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            clamav_dir = root / "CLAMAV"
            with mock.patch.object(update_db, "ROOT", root):
                with mock.patch.object(update_db, "CLAMAV_DIR", clamav_dir):
                    with self.assertRaisesRegex(RuntimeError, "main.cvd"):
                        update_db.main()
            self.assertTrue(clamav_dir.is_dir())

    def test_generates_dos_and_mini_databases_with_independent_limits(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            clamav_dir = root / "CLAMAV"
            clamav_dir.mkdir()
            (clamav_dir / "main.cvd").write_bytes(b"main")
            virendb_dir = root / "VIRENDB"
            virendb_dir.mkdir()

            def fake_run(arguments, cwd=None, check=False):
                Path(cwd, "main.ndb").write_text(
                    "".join(
                        f"Signature{index:04d}:0:*:AA\n"
                        for index in range(5000)
                    ),
                    encoding="ascii",
                )
                Path(cwd, "main.hdb").write_text(
                    "a" * 32 + ":12:Main.Hash\n",
                    encoding="ascii",
                )
                return SimpleNamespace(returncode=0)

            with ExitStack() as stack:
                stack.enter_context(mock.patch.object(update_db, "ROOT", root))
                stack.enter_context(
                    mock.patch.object(update_db, "CLAMAV_DIR", clamav_dir)
                )
                stack.enter_context(
                    mock.patch.object(
                        update_db, "VIRENDB_DIR", virendb_dir
                    )
                )
                stack.enter_context(
                    mock.patch.object(
                        update_db,
                        "find_clamav_tool",
                        side_effect=lambda name: name,
                    )
                )
                stack.enter_context(
                    mock.patch.object(
                        update_db.subprocess, "run", side_effect=fake_run
                    )
                )
                self.assertEqual(update_db.main(), 0)

            dos_database = (virendb_dir / "KAVDOS.DAT").read_text(
                encoding="ascii"
            )
            dos_path = virendb_dir / "KAVDOS.DAT"
            mini_path = virendb_dir / "KAVWMINI.DAT"
            mini_database = mini_path.read_text(encoding="ascii")
            self.assertEqual(
                len(dos_database.splitlines()) - 1,
                update_db.MAX_DOS_SIGNATURES,
            )
            self.assertEqual(len(mini_database.splitlines()) - 1, 5000)
            self.assertLessEqual(
                dos_path.stat().st_size, update_db.MAX_DOS_DATABASE_BYTES
            )
            self.assertGreater(mini_path.stat().st_size, len(dos_database))
            self.assertLessEqual(
                mini_path.stat().st_size, update_db.MAX_MINI_DATABASE_BYTES
            )
            self.assertEqual(
                {path.name for path in virendb_dir.iterdir()},
                {"KAVEXT.HDB", "KAVEXT.NDB", "KAVDOS.DAT", "KAVWMINI.DAT"},
            )


if __name__ == "__main__":
    unittest.main()
