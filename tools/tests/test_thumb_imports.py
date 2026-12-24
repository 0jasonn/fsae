import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from elftools.elf.elffile import ELFFile


ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "tools" / "thumb_imports.py"
IMPORTS = [
    {"name": "func_021870c0", "address": "0x021870c0"},
    {"name": "func_0218aa9c", "address": "0x0218aa9c"},
]


class ThumbImportTests(unittest.TestCase):
    def run_tool(self, directory, entries, output_name="objects"):
        config = directory / "imports.json"
        config.write_text(json.dumps(entries), encoding="utf-8")
        output = directory / output_name
        result = subprocess.run(
            [sys.executable, str(TOOL), str(config), str(output)],
            capture_output=True, text=True,
        )
        return result, output

    def test_emits_metadata_only_thumb_function_objects_deterministically(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp)
            first, output = self.run_tool(directory, IMPORTS, "first")
            second, other = self.run_tool(directory, IMPORTS, "second")
            self.assertEqual(first.returncode, 0, first.stderr)
            self.assertEqual(second.returncode, 0, second.stderr)
            self.assertEqual({p.name for p in output.iterdir()},
                             {entry["name"] + ".o" for entry in IMPORTS})
            for entry in IMPORTS:
                name = entry["name"]
                obj = output / (name + ".o")
                self.assertEqual(obj.read_bytes(), (other / obj.name).read_bytes())
                with obj.open("rb") as stream:
                    elf = ELFFile(stream)
                    self.assertEqual(elf.header["e_type"], "ET_REL")
                    self.assertEqual(elf.header["e_machine"], "EM_ARM")
                    symtab = elf.get_section_by_name(".symtab")
                    function = symtab.get_symbol_by_name(name)[0]
                    mapping = symtab.get_symbol_by_name("$t")[0]
                    self.assertEqual(function["st_info"]["bind"], "STB_GLOBAL")
                    self.assertEqual(function["st_info"]["type"], "STT_FUNC")
                    self.assertEqual(function["st_size"], 0)
                    self.assertEqual(mapping["st_info"]["bind"], "STB_LOCAL")
                    self.assertEqual(mapping["st_info"]["type"], "STT_NOTYPE")
                    self.assertEqual(function["st_shndx"], mapping["st_shndx"])
                    marker = elf.get_section(function["st_shndx"])
                    self.assertEqual(marker["sh_type"], "SHT_NOBITS")
                    self.assertTrue(marker["sh_flags"] & 0x2)  # SHF_ALLOC
                    self.assertTrue(marker["sh_flags"] & 0x4)  # SHF_EXECINSTR
                    self.assertGreater(marker["sh_size"], 0)
                    self.assertEqual(function["st_value"], mapping["st_value"])
                    self.assertFalse(any(
                        section["sh_type"] == "SHT_PROGBITS" and section["sh_flags"] & 0x2
                        for section in elf.iter_sections()
                    ))  # SHF_ALLOC

    def test_arm_entry_gets_arm_mapping_symbol(self):
        with tempfile.TemporaryDirectory() as temp:
            result, output = self.run_tool(
                Path(temp), [{"name": "func_02187720", "address": "0x02187720", "mode": "arm"}])
            self.assertEqual(result.returncode, 0, result.stderr)
            with (output / "func_02187720.o").open("rb") as stream:
                elf = ELFFile(stream)
                symtab = elf.get_section_by_name(".symtab")
                self.assertIsNone(symtab.get_symbol_by_name("$t"))
                mapping = symtab.get_symbol_by_name("$a")[0]
                function = symtab.get_symbol_by_name("func_02187720")[0]
                self.assertEqual(function["st_value"], mapping["st_value"])
                marker = elf.get_section(function["st_shndx"])
                self.assertEqual(marker["sh_type"], "SHT_NOBITS")
                self.assertEqual((marker["sh_size"], marker["sh_addralign"]), (4, 4))

    def test_rejects_invalid_configuration(self):
        cases = {
            "duplicate": [IMPORTS[0], IMPORTS[0]],
            "odd address": [{"name": "func_021870c1", "address": "0x021870c1"}],
            "below payload": [{"name": "func_021870be", "address": "0x021870be"}],
            "at payload end": [{"name": "func_0218b840", "address": "0x0218b840"}],
            "name mismatch": [{"name": "func_021870c0", "address": "0x021870c2"}],
            "unknown mode": [{**IMPORTS[0], "mode": "jazelle"}],
            "misaligned arm": [{"name": "func_021870c2", "address": "0x021870c2", "mode": "arm"}],
            "extra key": [{**IMPORTS[0], "size": 2}],
        }
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp)
            for index, (description, entries) in enumerate(cases.items()):
                with self.subTest(description=description):
                    result, output = self.run_tool(directory, entries, f"invalid{index}")
                    self.assertNotEqual(result.returncode, 0)
                    self.assertFalse(output.exists())


if __name__ == "__main__":
    unittest.main()
