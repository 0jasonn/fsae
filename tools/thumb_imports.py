#!/usr/bin/env python3
"""Metadata-only imports for Thumb entry points in the original ARM9i payload.

INITi_DoAutoload copies ARM9i file [4, 0x4784) to [0x021870c0,
0x0218b840). The linker needs a $t mapping symbol to emit BLX. Each
NOBITS marker occupies no file bytes and describes an existing external entry,
not an implementation or a function with a known extent.
"""
import json
import re
import struct
import sys
from pathlib import Path

PAYLOAD_START = 0x021870c0
PAYLOAD_END = 0x0218b840


def load_imports(path):
    data = json.loads(Path(path).read_text())
    if not isinstance(data, list) or not data:
        raise ValueError("Thumb imports must be a nonempty list")
    result, names, addresses = [], set(), set()
    for entry in data:
        if not isinstance(entry, dict) or set(entry) != {"name", "address"}:
            raise ValueError("Each Thumb import requires only name and address")
        name, raw = entry["name"], entry["address"]
        if not isinstance(name, str) or not re.fullmatch(r"func_[0-9a-f]{8}", name):
            raise ValueError(f"Invalid Thumb import name: {name!r}")
        if not isinstance(raw, str) or not re.fullmatch(r"0x[0-9a-f]{8}", raw):
            raise ValueError(f"Invalid Thumb import address: {raw!r}")
        address = int(raw, 16)
        if (address != int(name[5:], 16) or address % 2 or
                not PAYLOAD_START <= address or address + 2 > PAYLOAD_END):
            raise ValueError(f"Thumb entry is outside the loaded ARM9i payload: {name}")
        if name in names or address in addresses:
            raise ValueError(f"Duplicate Thumb import: {name}")
        names.add(name)
        addresses.add(address)
        result.append((name, address))
    return result


def emit_import(name):
    strings = b'\0$t\0' + name.encode('ascii') + b'\0'
    shstr = b'\0.text\0.symtab\0.strtab\0.shstrtab\0'
    symbols = bytes(16)
    symbols += struct.pack('<IIIBBH', 1, 0, 0, 0, 0, 1)  # local $t, STT_NOTYPE
    symbols += struct.pack('<IIIBBH', 4, 0, 0, 0x12, 0, 1)  # global STT_FUNC, unknown size
    symoff = 52
    stroff = symoff + len(symbols)
    shstroff = stroff + len(strings)
    shoff = (shstroff + len(shstr) + 3) & ~3
    ident = b'\x7fELF\x01\x01\x01' + bytes(9)
    header = struct.pack('<16sHHIIIIIHHHHHH', ident, 1, 40, 1, 0, 0, shoff,
                         0x2100000, 52, 0, 0, 40, 5, 4)
    sections = [bytes(40),
        struct.pack('<IIIIIIIIII', 1, 8, 6, 0, 0, 2, 0, 0, 2, 0),
        struct.pack('<IIIIIIIIII', 7, 2, 0, 0, symoff, len(symbols), 3, 2, 4, 16),
        struct.pack('<IIIIIIIIII', 15, 3, 0, 0, stroff, len(strings), 0, 0, 1, 0),
        struct.pack('<IIIIIIIIII', 23, 3, 0, 0, shstroff, len(shstr), 0, 0, 1, 0)]
    data = header + symbols + strings + shstr
    return data + bytes(shoff - len(data)) + b''.join(sections)


def main():
    config, output = map(Path, sys.argv[1:])
    imports = load_imports(config)
    output.mkdir(parents=True, exist_ok=True)
    for name, _ in imports:
        (output / f'{name}.o').write_bytes(emit_import(name))


if __name__ == '__main__':
    main()
