#!/usr/bin/env python3
"""Links the ARM9 image: link_arm9.py LCF OBJECTS_FILE LINKER ARGS...

The secure area (0x02004000-0x02004800) holds the BIOS call stubs between filler data, several of them at addresses that
are only 2-byte aligned. The compiler and dsd align every .text section to 4, and the linker honours the larger of that
and ALIGNALL. So the objects that the linker script lists under ALIGNALL(2) (see generate_lcf.py) get the section
alignment 2 before the linker runs. Their contents do not change.
"""
import os
import re
import struct
import subprocess
import sys
from pathlib import Path


def align_text(data, alignment):
    """Sets the alignment of the .text sections of an ELF32 little-endian object; returns True when something changed."""
    if data[:4] != b"\x7fELF":
        raise ValueError("not an ELF object")
    headers = struct.unpack_from("<I", data, 32)[0]
    count, names_index = struct.unpack_from("<HH", data, 48)
    names = struct.unpack_from("<I", data, headers + 40 * names_index + 16)[0]
    changed = False
    for i in range(count):
        header = headers + 40 * i
        start = names + struct.unpack_from("<I", data, header)[0]
        if data[start:data.index(b"\0", start)] == b".text" and struct.unpack_from("<I", data, header + 32)[0] != alignment:
            struct.pack_into("<I", data, header + 32, alignment)
            changed = True
    return changed


def halfword_objects(lcf):
    """Object names between ALIGNALL(2) and the next ALIGNALL."""
    m = re.search(r"ALIGNALL\(2\);(.*?)ALIGNALL", lcf, re.S)
    return set(re.findall(r"(\S+\.o)\(\.text\)", m[1])) if m else set()


def main():
    lcf, objects_file, *command = sys.argv[1:]
    names = halfword_objects(Path(lcf).read_text())
    for line in Path(objects_file).read_text().splitlines():
        path = Path(line.strip().strip('"').replace("\\", "/"))
        if path.name not in names:
            continue
        names.discard(path.name)
        data = bytearray(path.read_bytes())
        if align_text(data, 2):
            stat = path.stat()
            path.write_bytes(data)
            os.utime(path, ns=(stat.st_atime_ns, stat.st_mtime_ns))  # still up to date for ninja
    if names:
        raise SystemExit(f"{objects_file}: missing {', '.join(sorted(names))}")
    return subprocess.run(command).returncode


if __name__ == "__main__":
    sys.exit(main())
