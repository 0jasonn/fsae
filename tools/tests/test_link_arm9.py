import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent.parent))
from generate_lcf import align_secure_area  # noqa: E402
from link_arm9 import align_text, halfword_objects  # noqa: E402

DELINKS = "src/sdk/init/init_startup.c:\n    complete\n    .text       start:0x02004800 end:0x02004fb0\n"
LAYOUT = ("        ALIGNALL(4);\n        ARM9_TEXT_START = .;\n        gap_0.o(.text)\n        bios_mod.o(.text)\n"
          "        init_startup.o(.text)\n        main.o(.text)\n        ALIGNALL(4);\n")


def make_object():
    names = b"\0.text\0.data\0"
    data = bytearray(52)
    data[:4] = b"\x7fELF"
    sections = [(1, 4), (7, 4), (0, 1)]
    struct.pack_into("<I", data, 32, 52 + len(names))
    struct.pack_into("<HH", data, 48, len(sections), 2)
    data += names
    for i, (name, align) in enumerate(sections):
        data += struct.pack("<10I", name, 0, 0, 0, 52 if i == 2 else 0, 0, 0, 0, align, 0)
    return data


class LinkArm9Test(unittest.TestCase):
    def test_only_secure_area_is_halfword_aligned(self):
        self.assertEqual(halfword_objects(align_secure_area(LAYOUT, DELINKS)), {"gap_0.o", "bios_mod.o"})

    def test_missing_boundary_is_an_error(self):
        with self.assertRaises(ValueError):
            align_secure_area(LAYOUT, "")

    def test_only_text_alignment_changes(self):
        data = make_object()
        before = bytes(data)
        self.assertTrue(align_text(data, 2))
        self.assertEqual([i for i in range(len(data)) if data[i] != before[i]], [len(before) - 120 + 32])
        self.assertFalse(align_text(data, 2))


if __name__ == "__main__":
    unittest.main()
