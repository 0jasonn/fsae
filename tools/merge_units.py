#!/usr/bin/env python3
"""Merges the split files of one module back together once nothing separates them.

dsd needs every unit to cover one unbroken address range, so a module whose functions are interrupted by a
not-yet-decompiled function is split into module.cpp, module_2.cpp, ... When the gap is filled, the neighbouring units
of the same module (same directory, same name without the _N suffix) touch, and this tool joins them: the code of the
later files is appended to the first one (includes, declarations and struct definitions it already has are dropped),
the delinks units become one, and the merged file is checked with trymatch. A chain whose merge does not compile or
match is left as it was. Only units with nothing but a .text section are merged.
usage: merge_units.py [--dry] [--ranges 0xSTART-0xEND,...]
  --ranges: only chains whose first unit starts in one of these ranges (a team merging only its own files)
"""
import re, subprocess, sys
from pathlib import Path

ROOT = Path(__file__).parent.parent
DELINKS = ROOT / "config/eur/arm9/delinks.txt"
DRY = "--dry" in sys.argv
RANGES = []
if "--ranges" in sys.argv:
    for r in sys.argv[sys.argv.index("--ranges") + 1].split(","):
        lo, hi = r.split("-")
        RANGES.append((int(lo, 16), int(hi, 16)))
UNIT = re.compile(r"^(src/\S+\.(?:c|cpp)):\n((?:    .*\n)+)\n?", re.M)
STRUCT = re.compile(r"^typedef struct (\w+) \{.*?^\} \1;[^\n]*\n", re.S | re.M)


def module(path):
    return re.sub(r"_\d+$", "", path.rsplit(".", 1)[0])


def units():
    out = []
    for m in UNIT.finditer(DELINKS.read_text()):
        secs = re.findall(r"^\s+(\.\w+)\s+start:0x([0-9a-f]+) end:0x([0-9a-f]+)", m.group(2), re.M)
        if len(secs) == 1 and secs[0][0] == ".text":
            out.append((int(secs[0][1], 16), int(secs[0][2], 16), m.group(1)))
    return sorted(out)


def chains():
    us, out, cur = units(), [], []
    for u in us:
        if cur and cur[-1][1] == u[0] and module(cur[-1][2]) == module(u[2]):
            cur.append(u)
        else:
            if len(cur) > 1:
                out.append(cur)
            cur = [u]
    if len(cur) > 1:
        out.append(cur)
    if RANGES:
        out = [c for c in out if any(lo <= c[0][0] < hi for lo, hi in RANGES)]
    return out


def merged_text(paths):
    base = (ROOT / paths[0]).read_text(encoding="utf-8").rstrip("\n")
    have_lines = set(base.split("\n"))
    have_structs = set(STRUCT.findall(base))
    for p in paths[1:]:
        text = (ROOT / p).read_text(encoding="utf-8")
        text = STRUCT.sub(lambda m: "" if m.group(1) in have_structs else m.group(0), text)
        have_structs |= set(STRUCT.findall(text))
        keep = []
        for line in text.split("\n"):
            decl = line.startswith(("#include", "extern ", "typedef ", "struct ", "#define ")) or \
                re.match(r"^[A-Za-z_][\w \*]*\w+\([^)]*\);\s*(//.*)?$", line)  # column 0 only: not a call statement
            if decl and line in have_lines:
                continue
            keep.append(line)
            have_lines.add(line)
        body = "\n".join(keep)
        incs = [l for l in body.split("\n") if l.startswith("#include")]
        body = "\n".join(l for l in body.split("\n") if not l.startswith("#include"))
        if incs:  # a new include goes to the top with the others
            lines = base.split("\n")
            last = max(i for i, l in enumerate(lines) if l.startswith("#include"))
            lines[last + 1:last + 1] = incs
            base = "\n".join(lines)
        base += "\n\n" + body.strip("\n")
    return re.sub(r"\n{3,}", "\n\n", base) + "\n"


def matches(path, count):
    r = subprocess.run([sys.executable, str(ROOT / "tools/trymatch.py"), str(path), "-q"], capture_output=True, text=True)
    return f"{count} match, 0 differ" in r.stdout


def func_count(paths):
    n = 0
    for p in paths:
        r = subprocess.run([sys.executable, str(ROOT / "tools/trymatch.py"), str(ROOT / p), "-q"], capture_output=True, text=True)
        m = re.search(r"(\d+) match, 0 differ", r.stdout)
        if not m:
            return None
        n += int(m.group(1))
    return n


# chains that did not merge, with a hash of their files, so unchanged ones are not retried at every integration
FAILED = ROOT / "scratch/merge_failed.txt"
failed = set(FAILED.read_text().split(chr(10))) if FAILED.exists() else set()


def key(paths):
    import hashlib
    h = hashlib.sha1("".join((ROOT / p).read_text(encoding="utf-8") for p in paths).encode()).hexdigest()[:12]
    return "+".join(paths) + " " + h


done = 0
for chain in chains():
    paths = [u[2] for u in chain]
    # the merged file takes the plain module name when that name is one of the pieces, else the first piece's name
    target = module(paths[0]) + Path(paths[0]).suffix
    target = target if target in paths else paths[0]
    if DRY:
        print(f"{' + '.join(paths)} -> {target}")
        done += 1
        continue
    if key(paths) in failed:
        continue
    count = func_count(paths)
    if count is None:
        print(f"skip {paths[0]}: a piece does not match on its own")
        failed.add(key(paths))
        FAILED.write_text(chr(10).join(sorted(failed)))
        continue
    saved = {p: (ROOT / p).read_text(encoding="utf-8") for p in paths}
    text = merged_text(paths)
    for p in paths:
        (ROOT / p).unlink()
    (ROOT / target).write_text(text, encoding="utf-8", newline="\n")
    if not matches(ROOT / target, count):
        (ROOT / target).unlink()
        for p, t in saved.items():
            (ROOT / p).write_text(t, encoding="utf-8", newline="\n")
        print(f"undone {target}: merged file does not compile or match")
        failed.add(key(paths))
        FAILED.write_text(chr(10).join(sorted(failed)))
        continue
    d = DELINKS.read_text()
    pos = re.search(rf"^{re.escape(paths[0])}:\n", d, re.M).start()
    unit = f"{target}:\n    complete\n    .text       start:{chain[0][0]:#010x} end:{chain[-1][1]:#010x}\n\n"
    d = d[:pos] + "\x00\n" + d[pos:]  # marks where the merged unit goes (on its own line, so ^ still finds the piece)
    for p in paths:  # remove every piece first, the target name included, then insert the merged unit
        d = re.sub(rf"^{re.escape(p)}:\n(?:    .*\n)+\n?", "", d, count=1, flags=re.M)
    DELINKS.write_text(d.replace("\x00\n", unit), newline="\n")
    done += 1
    print(f"{' + '.join(paths)} -> {target}")
print(f"{done} chains merged")
