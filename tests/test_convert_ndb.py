import tempfile
import unittest
from pathlib import Path

from tools.convert_ndb import convert_ndb, convert_ndb_files


class ConvertNdbTests(unittest.TestCase):
    def test_converts_safe_subset_and_preserves_date(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            source = root / "input.ndb"
            destination = root / "virendb" / "converted.dat"
            source.write_text(
                "# DATE=2026-12-05\n"
                "# ClamAV source\n"
                "Simple.Pattern:0:*:414243\n"
                "PE.Pattern:1:*:414243\n"
                "Fixed.Offset:0:12:414243\n"
                "Wildcard:0:*:41??\n",
                encoding="ascii",
            )

            converted, skipped = convert_ndb(source, destination)

            self.assertEqual((converted, skipped), (1, 3))
            self.assertEqual(
                destination.read_text(encoding="ascii"),
                "# DATE=2026-12-05\nSimple.Pattern=414243\n",
            )

    def test_malformed_input_does_not_replace_destination(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            source = root / "input.ndb"
            destination = root / "converted.dat"
            source.write_text("malformed\n", encoding="ascii")
            destination.write_text("existing\n", encoding="ascii")

            with self.assertRaisesRegex(ValueError, "malformed NDB row"):
                convert_ndb(source, destination)

            self.assertEqual(
                destination.read_text(encoding="ascii"), "existing\n"
            )

    def test_merges_sources_with_current_date_and_dos_limit(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            first = root / "daily.ndb"
            second = root / "main.ndb"
            destination = root / "KAVDB.DAT"
            first.write_text(
                "# DATE=2026-12-01\nOne:0:*:AA\nTwo:0:*:BB\n",
                encoding="ascii",
            )
            second.write_text("Three:0:*:CC\n", encoding="ascii")

            converted, skipped = convert_ndb_files(
                (first, second),
                destination,
                max_signatures=2,
                database_date="2026-12-05",
            )

            self.assertEqual((converted, skipped), (2, 1))
            self.assertEqual(
                destination.read_text(encoding="ascii"),
                "# DATE=2026-12-05\nOne=AA\nTwo=BB\n",
            )

    def test_enforces_byte_limit_without_a_signature_count_limit(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            source = root / "input.ndb"
            destination = root / "mini.dat"
            source.write_text(
                "One:0:*:AA\nTwo:0:*:BB\nThree:0:*:CC\n",
                encoding="ascii",
            )

            converted, skipped = convert_ndb_files(
                (source,),
                destination,
                max_signatures=None,
                database_date="2026-12-05",
                max_output_bytes=32,
            )

            self.assertEqual((converted, skipped), (2, 1))
            self.assertEqual(destination.stat().st_size, 32)
            self.assertEqual(
                destination.read_text(encoding="ascii"),
                "# DATE=2026-12-05\nOne=AA\nTwo=BB\n",
            )


if __name__ == "__main__":
    unittest.main()
