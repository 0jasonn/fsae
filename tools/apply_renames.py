#!/usr/bin/env python3
"""Applies a renames file to the symbol files, src/ (.c, .cpp, .s) and include/.

usage: apply_renames.py RENAMES [--dry-run] [--wip]

RENAMES has one `old new` pair per line; blank lines and everything after a `#` are ignored, any other line is an error.
A C++ function is given by its plain name: `func_0204a110 Telop_End` also turns _Z12func_0204a110v into _Z9Telop_Endv,
in symbols.txt and in the assembly files, which name C++ functions in the mangled form.
Everything is checked before the first file is written. A new name that is already a symbol, or that the code already uses
(a local, a field, a macro), is refused.
--wip  also updates src/wip and include/wip, where the new names may already be in use (for integrate_wip.py).
"""
import argparse, re, sys
from pathlib import Path

ROOT = Path(__file__).parent.parent
CONFIG = ROOT / "config/eur/arm9"
SYMBOLS = [CONFIG / "symbols.txt", CONFIG / "itcm/symbols.txt", CONFIG / "dtcm/symbols.txt"]
LCF = CONFIG / "linker_symbols.lcf"
OTHER_CONFIG = [LCF, CONFIG / "function_sections.json", CONFIG / "arm9i_thumb_imports.json"]
WORD = re.compile(r"[A-Za-z_]\w*")
INCLUDE = re.compile(r"[ \t]*#[ \t]*include\b")
COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)


def plain(name):
    m = re.match(r"_Z(\d+)", name)
    return name[m.end():m.end() + int(m.group(1))] if m else name


def read_pairs(path):
    pairs = {}
    for n, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        words = line.split("#")[0].split()
        if not words:
            continue
        if len(words) != 2 or not all(WORD.fullmatch(w) for w in words):
            sys.exit(f"{path}:{n}: expected `old new  # reason`, got: {line.strip()}")
        old, new = words
        if old in pairs:
            sys.exit(f"{path}:{n}: {old} is renamed twice")
        if new in pairs.values():
            sys.exit(f"{path}:{n}: {new} is given to two symbols")
        pairs[old] = new
    return pairs


def renamer(pairs):
    """Function that applies the renames to a text, to whole identifiers and inside mangled names. The file names of
    #include lines stay: renaming a symbol does not rename the header called after it."""
    by_length = {f"{len(old)}{old}": f"{len(new)}{new}" for old, new in pairs.items()}
    embedded = re.compile(r"(?<!\d)(?:" + "|".join(map(re.escape, by_length)) + ")") if pairs else None

    def word(m):
        w = m.group(0)
        if w in pairs:
            return pairs[w]
        return embedded.sub(lambda e: by_length[e.group(0)], w) if embedded and w.startswith("_Z") else w
    return lambda text: "".join(line if INCLUDE.match(line) else WORD.sub(word, line) for line in text.splitlines(True))


def source_files(wip):
    for folder, suffixes in (("src", (".c", ".cpp", ".s")), ("include", (".h",))):
        for f in sorted((ROOT / folder).rglob("*")):
            if f.suffix in suffixes and f.is_file() and (wip or f.relative_to(ROOT).parts[1] != "wip"):
                yield f


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("renames", type=Path)
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--wip", action="store_true")
    args = ap.parse_args()
    pairs = read_pairs(args.renames)

    symbols = [l.split(" ", 1)[0] for f in SYMBOLS for l in f.read_text(encoding="utf-8").splitlines() if l.strip()]
    symbols += re.findall(r"^\s*(\w+)\s*=", LCF.read_text(encoding="utf-8"), re.M)
    by_plain = {}
    for s in symbols:
        by_plain.setdefault(plain(s), set()).add(s)
    problems = []
    for old, new in pairs.items():
        found = by_plain.get(old, set())
        if len(found) != 1:
            problems.append(f"{old} is not a symbol" if not found else f"{old} is ambiguous: {', '.join(sorted(found))}")
        if new in by_plain:
            problems.append(f"{new} is already a symbol")

    rename = renamer(pairs)
    new_names, changed = set(pairs.values()), []
    for f in [*SYMBOLS, *OTHER_CONFIG, *source_files(args.wip)]:
        if not f.exists():
            continue
        text = f.read_text(encoding="utf-8")
        if f.suffix in (".c", ".cpp", ".h") and not args.wip:
            code = COMMENT.sub(lambda m: "\n" * m.group(0).count("\n"), text)
            for n, line in enumerate(code.split("\n"), 1):
                for w in new_names.intersection(WORD.findall(line)):
                    problems.append(f"{w} is already used in {f.relative_to(ROOT).as_posix()}:{n}: {line.strip()}")
        new_text = rename(text)
        if new_text != text:
            changed.append((f, new_text))
    if problems:
        sys.exit("\n".join(problems) + "\nnothing changed")
    for f, text in changed:
        if not args.dry_run:
            f.write_text(text, encoding="utf-8", newline="\n")
        print("would update" if args.dry_run else "updated", f.relative_to(ROOT).as_posix())
    print(f"{'checked' if args.dry_run else 'applied'} {len(pairs)} renames")


if __name__ == "__main__":
    main()
