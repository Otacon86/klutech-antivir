import tempfile
import unittest
from pathlib import Path

from tools.filter_db import build_extended_database


class ExtendedDatabaseTests(unittest.TestCase):
    def test_merges_more_than_dos_limit_without_filtering_records(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            root = Path(temporary_directory)
            source = root / "unpacked"
            source.mkdir()
            first = source / "first.ndb"
            second = source / "second.ndb"
            hdb = source / "source.hdb"
            output = root / "KAVextended"

            first_rows = [
                f"Pattern{index}:0:*:{index % 256:02X}"
                for index in range(300)
            ]
            first.write_text("\n".join(first_rows), encoding="ascii")
            second.write_text(
                "Extended:2:EP+1:41??\n",
                encoding="ascii",
            )
            hdb.write_text("a" * 32 + ":12:Hash.Test\n", encoding="ascii")

            hdb_count, ndb_count = build_extended_database(
                (first, second), (hdb,), output
            )

            ndb_contents = (output / "KAVNDB.NDB").read_text(
                encoding="ascii"
            )
            self.assertEqual((hdb_count, ndb_count), (1, 2))
            self.assertEqual(len(ndb_contents.splitlines()), 301)
            self.assertIn("Pattern299:0:*:2B", ndb_contents)
            self.assertTrue(ndb_contents.endswith("Extended:2:EP+1:41??\n"))
            self.assertEqual(
                (output / "KAVHDB.HDB").read_text(encoding="ascii"),
                "a" * 32 + ":12:Hash.Test\n",
            )
            self.assertLessEqual(len((output / "KAVHDB.HDB").stem), 8)
            self.assertLessEqual(len((output / "KAVNDB.NDB").stem), 8)


if __name__ == "__main__":
    unittest.main()
