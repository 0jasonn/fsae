"""Checks the text handling of apply_renames.py and rename_field.py; needs neither the compiler nor the ROM."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import apply_renames
import rename_field


class ApplyRenamesTest(unittest.TestCase):
    def pairs(self, text):
        with tempfile.TemporaryDirectory() as tmp:
            f = Path(tmp) / "renames"
            f.write_text(text, encoding="utf-8")
            return apply_renames.read_pairs(f)

    def test_reasons_are_allowed_and_bad_lines_are_not(self):
        self.assertEqual(self.pairs("# note\n\nfunc_02000000 Foo  # why it is Foo\n"), {"func_02000000": "Foo"})
        for bad in ("func_02000000 Foo because\n", "a X\na Y\n", "a X\nb X\n"):
            with self.assertRaises(SystemExit):
                self.pairs(bad)

    def test_plain_and_mangled_names(self):
        rename = apply_renames.renamer({"func_02083d18": "MoveBack", "data_02000000": "gFoo"})
        self.assertEqual(rename("    bl _Z13func_02083d18P9OBJ_WORK_ii ; func_02083d18"),
                         "    bl _Z8MoveBackP9OBJ_WORK_ii ; MoveBack")
        self.assertEqual(rename("data_02000000[1] data_020000001 xdata_02000000"), "gFoo[1] data_020000001 xdata_02000000")
        header = '#include "engine/data_02000000.h"\n'  # the header keeps its file name
        self.assertEqual(rename(header + "data_02000000 = 1;\n"), header + "gFoo = 1;\n")


class RenameFieldTest(unittest.TestCase):
    HEADER = """typedef struct Tag {
    /* 04 */ u8 unk_04[8]; // unk_04 in a comment
    struct { u16 a, unk_0c; } pos;
    void (*unk_10)(int unk_04);
} Name;
struct Other { u8 unk_04; };
inline int f(Name *n) { return n->unk_04[0]; }
"""

    def lines(self, field):
        return [self.HEADER.count("\n", 0, d[0]) + 1 for d in rename_field.declarations(self.HEADER, field)]

    def test_declarations(self):
        self.assertEqual(self.lines("unk_0c"), [3])
        self.assertEqual(self.lines("unk_10"), [4])
        self.assertEqual(self.lines("unk_04"), [2, 6])  # not the parameter on line 4 or the access on line 7
        names = rename_field.declarations(self.HEADER, "unk_0c")[0][1]
        self.assertEqual([b["names"] for b in names], [{"pos"}, {"Tag", "Name"}])

    def test_compiler_errors(self):
        output = ("### mwccarm.exe Compiler:\r\n#      In: include\\a.h\r\n#    From: src\\b.cpp\r\n# ---\r\n"
                  "#       3: x->unk_1 + y->unk_1; \r\n#   Error:                ^^^^^\r\n#   undefined identifier 'unk_1'\r\n"
                  "### mwccarm.exe Compiler:\r\n#       9: z->unk_1; \r\n#   Error:       ^\r\n#   'unk_1' is not a member\r\n")
        errors = rename_field.parse_errors(output, rename_field.ROOT / "src/b.cpp")
        self.assertEqual([(rename_field.rel(e[0]), e[1]) for e in errors], [("include/a.h", 3), ("include/a.h", 9)])
        text = "\n\nx->unk_1 + y->unk_1;\n"
        offset = rename_field.access_offset(text, 3, errors[0][2], errors[0][3], "unk_1")
        self.assertEqual(offset, text.rindex("unk_1"))


if __name__ == "__main__":
    unittest.main()
