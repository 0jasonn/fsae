#!/usr/bin/env python3
"""Steps of the portable build (`ninja portable`).

The portable build is the normal one with some of the assembly files in src/gba replaced by C++ (src/gba/portable, same file
name). A replaced file keeps its place: the space up to the start of the next file stays reserved, so nothing else in the ROM moves.
src/gba/portable/gba_bridge.s goes into the space that the first replaced file leaves free.

  portable.py link BUILD_DIR PORTABLE_DIR DELINKS  linker script and object list, from those of the normal build
  portable.py rom BUILD_DIR PORTABLE_DIR           packaging configuration, from that of the normal build
"""
import re
import sys
from pathlib import Path

SOURCES = Path("src/gba/portable")
BRIDGE = "gba_bridge"


def link(build, portable, delinks):
    lcf = (build / "arm9.lcf").read_text()
    objects = (build / "objects.txt").read_text()
    ranges = delinks.read_text()
    for i, unit in enumerate(sorted(p.stem for p in SOURCES.glob("*.cpp"))):
        m = re.search(rf"(?m)^src/gba/{unit}\.s:\n(?:    .*\n)*?    \.text\s+start:0x\w+ end:0x(\w+)", ranges)
        if not m:
            raise SystemExit(f"{unit}: no .s file of this name in {delinks}")
        line = f"        {unit}.o(.text)\n"
        if lcf.count(line) != 1:
            raise SystemExit(f"{unit}: not found in the linker script")
        if f"{unit}.o(.data)" in lcf:
            raise SystemExit(f"{unit}: has tables, which this script cannot replace yet")
        bridge = f"        {BRIDGE}.o(.text)\n" if i == 0 else ""
        lcf = lcf.replace(line, line + bridge + f"        . = 0x{m[1]};\n")
        objects, n = re.subn(rf'(?m)^"[^"\n]*[\\/]gba[\\/]{unit}\.o"$', lambda _: f'"{portable / "src" / (unit + ".o")}"', objects)
        if n != 1:
            raise SystemExit(f"{unit}: not found in the object list")
    objects += f'"{portable / "src" / (BRIDGE + ".o")}"\n'
    (portable / "build").mkdir(parents=True, exist_ok=True)  # the linker writes the binaries there
    (portable / "arm9.lcf").write_text(lcf, newline="\n")
    (portable / "objects.txt").write_text(objects, newline="\n")


def rom(build, portable):
    """dsd would write these files into the folder of the normal build. The layout is the same, so its files are right here too."""
    for name in ("arm9", "itcm", "dtcm"):
        sizes = [(d / "build" / f"{name}.bin").stat().st_size for d in (build, portable)]
        if sizes[0] != sizes[1]:
            raise SystemExit(f"{name}.bin has {sizes[1]} bytes instead of {sizes[0]}: a C++ file does not fit into its space")
    for source in (build / "build").glob("*.yaml"):
        (portable / "build" / source.name).write_text(source.read_text().replace("../../../extract/", "../../../../extract/"),
                                                      newline="\n")


if __name__ == "__main__":
    {"link": link, "rom": rom}[sys.argv[1]](*map(Path, sys.argv[2:]))
