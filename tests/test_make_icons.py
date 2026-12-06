import struct
import tempfile
import unittest
from pathlib import Path

from tools.make_icons import generate_icons


class IconGenerationTests(unittest.TestCase):
    def test_generates_uncompressed_legacy_ico_frames(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            output_dir = Path(temporary_directory) / "RES"
            generate_icons(output_dir)

            for filename in ("KAVWIN.ICO", "KAVAUTO.ICO"):
                data = (output_dir / filename).read_bytes()
                reserved, icon_type, count = struct.unpack_from("<HHH", data)
                self.assertEqual((reserved, icon_type, count), (0, 1, 2))
                self.assertNotIn(b"\x89PNG\r\n\x1a\n", data)

                entries = []
                for index in range(count):
                    entry = struct.unpack_from("<BBBBHHII", data, 6 + 16 * index)
                    entries.append(entry)
                self.assertEqual(
                    [(entry[0], entry[1], entry[5]) for entry in entries],
                    [(16, 16, 4), (32, 32, 8)],
                )

                expected_offset = 6 + 16 * count
                for width, height, colors, reserved, planes, bpp, size, offset \
                        in entries:
                    self.assertEqual((reserved, planes), (0, 1))
                    self.assertEqual(offset, expected_offset)
                    self.assertEqual(colors, 16 if bpp == 4 else 0)
                    dib_size, dib_width, doubled_height, dib_planes, \
                        dib_bpp, compression = struct.unpack_from(
                            "<IiiHHI", data, offset
                        )
                    self.assertEqual(
                        (dib_size, dib_width, doubled_height, dib_planes,
                         dib_bpp, compression),
                        (40, width, height * 2, 1, bpp, 0),
                    )
                    palette_size = (1 << bpp) * 4
                    xor_stride = ((width * bpp + 31) // 32) * 4
                    mask_stride = ((width + 31) // 32) * 4
                    expected_size = (
                        40 + palette_size + xor_stride * height
                        + mask_stride * height
                    )
                    self.assertEqual(size, expected_size)
                    self.assertLessEqual(offset + size, len(data))
                    expected_offset += size
                self.assertEqual(expected_offset, len(data))


if __name__ == "__main__":
    unittest.main()
