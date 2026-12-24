#!/usr/bin/env python3
"""Generate the linker script, fixed symbols, and explicit function selections."""

import json
import re
import subprocess
import sys
from pathlib import Path

from thumb_imports import load_imports


def select_functions(layout, selections):
    """Keep a unit's mapped functions without placing incidental weak copies."""
    for obj, functions in selections.items():
        if not re.fullmatch(r"[\w.-]+\.o", obj) or not functions:
            raise ValueError(f"Invalid function selection for {obj!r}")
        if len(functions) != len(set(functions)):
            raise ValueError(f"Duplicate function selection for {obj}")
        if any(not re.fullmatch(r"[\w.$@]+", symbol) for symbol in functions):
            raise ValueError(f"Invalid function symbol for {obj}")
        pattern = rf"(?m)^([ \t]*){re.escape(obj)}\(\.text\)[ \t]*$"
        def replace(match):
            return "\n".join(f"{match[1]}OBJECT ({symbol}, {obj})" for symbol in functions)
        layout, count = re.subn(pattern, replace, layout)
        if count != 1:
            raise ValueError(f"Expected one .text selector for {obj}, found {count}")
    return layout


def main():
    dsd, config, lcf_path, symbols_path, objects_path = sys.argv[1:]
    subprocess.run([dsd, "--force-color", "lcf", "--config-path", config], check=True)

    lcf = Path(lcf_path)
    header, sections, layout = lcf.read_text().partition("SECTIONS {\n")
    if not sections:
        raise SystemExit(f"{lcf}: missing SECTIONS block")
    selections = Path(config).with_name("function_sections.json")
    if selections.exists():
        layout = select_functions(layout, json.loads(selections.read_text()))
    symbols = Path(symbols_path).read_text()
    imports_path = Path(config).with_name("arm9i_thumb_imports.json")
    if imports_path.exists():
        imports = load_imports(imports_path)
        # Separate output-less regions identify existing ARM9i entry points;
        # they do not extend ARM9, its BSS, or the original ARM9i payload.
        regions = "".join(f"    ARM9I_THUMB_{i} : ORIGIN = 0x{address:08x}\n"
                          for i, (_, address, _) in enumerate(imports))
        if header.count("MEMORY {") != 1:
            raise ValueError("Expected one MEMORY block")
        header = header.replace("MEMORY {", "MEMORY {\n" + regions, 1)
        markers = "".join(
            f"    .arm9i_thumb_{i} : {{ {name}.o(.text) }} > ARM9I_THUMB_{i}\n"
            for i, (name, _, _) in enumerate(imports))
        layout = markers + layout
        objects = Path(objects_path)
        object_dir = objects.parent / "thumb_imports"
        with objects.open("a", newline="\n") as out:
            for name, _, _ in imports:
                out.write(f'"{object_dir / (name + ".o")}"\n')
    lcf.write_text(header + sections + symbols + layout, newline="\n")


if __name__ == "__main__":
    main()
