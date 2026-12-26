#!/usr/bin/env python3
"""Renames a field of one struct and every access to it. The compiler decides which accesses belong to the struct.

usage: rename_field.py HEADER [STRUCT.]OLD NEW [--dry-run]

HEADER is the file with the struct (a .c/.cpp file for a file-local struct). STRUCT (tag or typedef name) is needed when
several structs of the header have a field OLD.

Only the declaration is renamed at first. Every unit that includes the header is then compiled, .cpp as C++ and .c as C99
like in the build: each access the compiler no longer accepts is one to this field and is renamed, until everything
compiles. An access to an equally named field of another struct never causes an error, so it is never touched.
Finally code, data and relocations of every unit are compared with those from before the rename. (Units whose source and
headers contain neither NEW nor OLD, other than as the declaration of a field, cannot be affected and are not compiled.) On any problem all files
are put back. Comments are not changed; those that still mention OLD are listed. src/wip and include/wip are left alone.
"""
import argparse, bisect, io, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
from trymatch import DEFAULT_FLAGS

CC = str(ROOT / "tools/mwccarm/dsi/1.2/mwccarm.exe")
COMMENT_OR_STRING = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", re.S)
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)


class Failure(Exception):
    pass


def read(path):
    return path.read_text(encoding="utf-8")


def write(path, text):
    path.write_text(text, encoding="utf-8", newline="\n")


def rel(path):
    return path.relative_to(ROOT).as_posix()


def blank(text):
    """The text with comments and strings replaced by spaces; offsets and lines stay the same."""
    return COMMENT_OR_STRING.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)


def declarations(text, field):
    """[(offset, names of the enclosing structs, innermost first, id of the struct body)] for each declaration."""
    code = blank(text)
    tokens = re.compile(rf"[{{}}]|(?<![\w.])(?<!->){re.escape(field)}(?!\w)")
    stack, found = [], []
    for m in tokens.finditer(code):
        if m.group(0) == "{":
            head = re.split(r"[;{}]", code[:m.start()])[-1]
            s = re.search(r"\b(?:struct|class|union)\b\s*(\w*)\s*(?::[^:].*)?$", head, re.S)
            stack.append({"struct": bool(s), "names": {s.group(1)} - {""} if s else set(), "id": m.start()})
        elif m.group(0) == "}":
            if stack:
                top = stack.pop()
                if top["struct"]:  # typedef names (or the name of a nested member)
                    tail = re.match(r"[\s*]*(\w+(?:\s*,[\s*]*\w+)*)?", code[m.end():]).group(1) or ""
                    top["names"].update(re.findall(r"\w+", tail))
        elif stack and stack[-1]["struct"]:
            # A declarator is followed by ; , [ : or, for a function pointer, a closing bracket.
            # Inside brackets only a function pointer's own name counts, not a parameter or an array size.
            member = re.split(r"[;{}]", code[:m.start()])[-1]
            inside = member.count("(") > member.count(")") and not re.search(r"\(\s*\*\s*$", member)
            if re.match(r"\s*[;,:\[)]", code[m.end():]) and not inside and member.count("[") == member.count("]"):
                found.append((m.start(), [b for b in reversed(stack) if b["struct"]], stack[-1]["id"]))
    return found


def pick_declaration(header, spec):
    struct, _, field = spec.rpartition(".")
    text = read(header)
    found = declarations(text, field)
    if struct:
        found = [d for d in found if any(struct in b["names"] for b in d[1])]
    if not found:
        raise Failure(f"no field {spec} in {rel(header)}")
    if len({d[2] for d in found}) > 1:
        where = "\n".join(f"  line {text.count(chr(10), 0, p) + 1}: {'/'.join(sorted(set().union(*(b['names'] for b in bs)))) or 'unnamed'}"
                          for p, bs, _ in found)
        raise Failure(f"{spec} is in several structs of {rel(header)}, give STRUCT.{field}:\n{where}")
    return field, [d[0] for d in found], found[0][2]


def affected_units(target):
    """Every unit of the build that is the file itself or includes it, directly or not."""
    listed = re.findall(r"^\s*(src/\S+\.(?:c|cpp)):", read(ROOT / "config/eur/arm9/delinks.txt"), re.M)
    direct = {}

    def includes(path):
        if path not in direct:
            names = INCLUDE.findall(read(path))
            options = [p for n in names for p in (path.parent / n, ROOT / "include" / n)]
            direct[path] = {Path(os.path.normpath(p)) for p in options if p.is_file()}
        return direct[path]

    units, closures = [], {}
    for unit in dict.fromkeys(ROOT / u for u in listed):
        seen, todo = {unit}, [unit]
        while todo:
            for p in includes(todo.pop()) - seen:
                seen.add(p)
                todo.append(p)
        if target in seen:
            units.append(unit)
            closures[unit] = seen
    return units, closures


def compile_unit(unit):
    """(contents of the object, None) or (None, compiler output)."""
    lang = ["-lang=c++"] if unit.suffix == ".cpp" else ["-lang=c99", "-requireprotos"]
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp) / "out.o"
        r = subprocess.run([CC, *DEFAULT_FLAGS.split(), *lang, "-i", "include", "-c", rel(unit), "-o", str(out)],
                           cwd=ROOT, capture_output=True, text=True, errors="replace")
        if r.returncode or not out.exists():
            return None, r.stdout + r.stderr
        return fingerprint(out.read_bytes()), None


def fingerprint(obj):
    """Everything of an object that reaches the ROM: allocated sections, their relocations and the symbols."""
    elf = ELFFile(io.BytesIO(obj))
    symtab = elf.get_section_by_name(".symtab")
    kept = {i for i, s in enumerate(elf.iter_sections()) if s["sh_flags"] & 2}
    out = []
    for i, s in enumerate(elf.iter_sections()):
        if i in kept:
            out.append((s.name, s["sh_type"], s["sh_size"], s.data() if s["sh_type"] != "SHT_NOBITS" else b""))
        elif s["sh_type"] in ("SHT_RELA", "SHT_REL") and s["sh_info"] in kept:
            for r in s.iter_relocations():
                sym = symtab.get_symbol(r["r_info_sym"])
                out.append((s.name, r["r_offset"], r["r_info_type"], r.entry.get("r_addend"), sym.name, sym["st_value"]))
    for sym in symtab.iter_symbols():
        if sym["st_shndx"] in kept or sym["st_shndx"] == "SHN_UNDEF":
            out.append((sym.name, sym["st_value"], sym["st_size"], sym["st_info"]["bind"], sym["st_shndx"]))
    return out


def parse_errors(output, unit):
    """[(file, line, source text shown, column of the marker, message)]; a block without a file name continues the last."""
    path, errors = unit, []
    for block in output.replace("\r", "").split("### mwccarm.exe Compiler:")[1:]:
        m = re.search(r"^#\s+(?:File|In): (.+?)\s*$", block, re.M)
        if m:
            path = Path(os.path.normpath(ROOT / m.group(1).replace("\\", "/")))
        m = re.search(r"^(#\s+(\d+): )(.*)\n(#\s+Error:\s*)(\^+).*\n((?:#.*\n?)*)", block, re.M)
        if m:
            errors.append((path, int(m.group(2)), m.group(3), len(m.group(4)) + len(m.group(5)) - 1 - len(m.group(1)),
                           " ".join(l.strip("# ") for l in m.group(6).splitlines())))
    return errors


def access_offset(text, line, shown, column, field):
    """Offset in the file of the access an error points at, or None when the line does not contain it (a macro)."""
    starts = [0] + [m.end() for m in re.finditer("\n", text)]
    if line > len(starts):
        return None
    end = starts[line] if line < len(starts) else len(text)
    word = re.compile(rf"(?<!\w){re.escape(field)}(?!\w)")
    source = [m.start() for m in word.finditer(blank(text), starts[line - 1], end)]
    if len(source) == 1:
        return source[0]
    printed = [m.start() for m in word.finditer(blank(shown))]
    if not source or len(printed) != len(source):
        return None
    return source[max(bisect.bisect_right(printed, column) - 1, 0)]  # the marker is on the name or just behind it


def rename(target, spec, new, dry_run):
    field, places, body = pick_declaration(target, spec)
    if not re.fullmatch(r"[A-Za-z_]\w*", new) or new == field:
        raise Failure(f"{new} is not a usable new name")
    if any(d[2] == body for d in declarations(read(target), new)):
        raise Failure(f"the struct already has a field {new}")
    units, closures = affected_units(target)
    if not units:
        raise Failure(f"no unit of the build includes {rel(target)}")
    mentions = set()  # files whose code has the new name, or the old one other than as the declaration of a field
    for f in sorted(set().union(*closures.values())):
        code = blank(read(f))
        if re.search(rf"^\s*#\s*define\s+{new}\b", code, re.M):
            raise Failure(f"{new} is a macro in {rel(f)}")
        hits = {m.start() for m in re.finditer(rf"\b(?:{re.escape(field)}|{new})\b", code)}
        if hits and hits - {d[0] for d in declarations(read(f), field)}:
            mentions.add(f)
    including = len(units)
    units = [u for u in units if closures[u] & mentions]
    original, sites = {}, 0

    def edit(path, offsets):
        text = read(path)
        original.setdefault(path, path.read_bytes())
        for p in sorted(offsets, reverse=True):
            assert text.startswith(field, p)
            text = text[:p] + new + text[p + len(field):]
        write(path, text)

    pool = ThreadPoolExecutor(os.cpu_count() or 2)
    done = False
    try:
        print(f"compiling {len(units)} of the {including} units that include {rel(target)}", flush=True)
        before = {}
        for unit, (obj, output) in zip(units, pool.map(compile_unit, units)):
            if obj is None:
                raise Failure(f"{rel(unit)} does not compile even before the rename:\n{output}")
            before[unit] = obj
        edit(target, places)
        waiting, after = units, {}
        while waiting:
            wrong, failed = {}, []
            for unit, (obj, output) in zip(waiting, pool.map(compile_unit, waiting)):
                if obj is not None:
                    after[unit] = obj
                    continue
                failed.append(unit)
                errors = parse_errors(output, unit)
                hits = [e for e in errors if re.search(rf"'{re.escape(field)}'", e[4])]
                if not hits:
                    raise Failure(f"{rel(unit)}: error not caused by an access to {field}:\n{output}")
                for path, line, shown, column, message in hits:
                    p = None
                    if path.is_file() and ROOT in path.parents and "wip" not in path.relative_to(ROOT).parts:
                        p = access_offset(read(path), line, shown, column, field)
                    if p is None:
                        raise Failure(f"{path}:{line}: cannot find the access to {field} (in a macro?): {shown.strip()}")
                    wrong.setdefault(path, set()).add(p)
            for path, offsets in wrong.items():
                edit(path, offsets)
                sites += len(offsets)
            # Files changed in this round are compiled again; a header fix can only concern units that failed on it.
            waiting = failed
        different = [rel(u) for u in units if before[u] != after[u]]
        if different:
            raise Failure("the generated code changed in " + ", ".join(different))
        done = True
    finally:
        pool.shutdown(cancel_futures=True)
        if not done or dry_run:
            for path, data in original.items():
                path.write_bytes(data)
    changed = sorted(original)
    print(f"{'would rename' if dry_run else 'renamed'} {spec} -> {new}: {sites} accesses in {len(changed)} files; "
          f"{len(units)} units compile to the same code")
    for path in changed:
        print(" ", rel(path))
    if not dry_run:
        for path in changed:
            text = read(path)
            for m in COMMENT_OR_STRING.finditer(text):
                if m.group(0).startswith("/") and re.search(rf"\b{re.escape(field)}\b", m.group(0)):
                    print(f"comment mentions {field}: {rel(path)}:{text.count(chr(10), 0, m.start()) + 1}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("header", type=Path)
    ap.add_argument("field", metavar="[STRUCT.]OLD")
    ap.add_argument("new", metavar="NEW")
    ap.add_argument("--dry-run", action="store_true", help="do everything, then put the files back")
    args = ap.parse_args()
    try:
        rename(args.header.resolve(), args.field, args.new, args.dry_run)
    except Failure as e:
        sys.exit(f"{e}\nnothing changed")


if __name__ == "__main__":
    main()
