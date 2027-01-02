#!/usr/bin/env python3
"""The portable build (`ninja portable`, docs/portable.md): the normal build with assembly files of src/gba replaced by C++.

src/gba/portable/gba_UNIT.cpp, together with any gba_UNIT_TOPIC.cpp, replaces src/gba/gba_UNIT.s. Neighbouring replaced files share
their space; what follows them keeps its address, so nothing else in the ROM moves. The same goes for the tables.

gba_bridge*.s there hold the routines in between C++ and the assembly that is left. Where a bridge mentions NAME_asm, the assembly
uses that name instead of NAME: for a C++ function NAME, NAME_asm is the entry for assembly callers that rely on more than a C
function promises; for an assembly routine NAME, NAME_asm is the routine itself and the bridge has NAME as an entry for C++.

  portable.py build BUILD_DIR OUT_DIR [SOURCE_DIR]  compiles and links; files in SOURCE_DIR come on top of src/gba/portable
  portable.py rom BUILD_DIR OUT_DIR                 packaging configuration, from that of the normal build
"""
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ASSEMBLY = Path("src/gba")
SOURCES = ASSEMBLY / "portable"
DELINKS = Path("config/eur/arm9/delinks.txt")


def symbols(path):
    """(defined, undefined) global symbols of an object file, and the size of its .bss."""
    data = path.read_bytes()
    headers, = struct.unpack_from("<I", data, 32)
    count = struct.unpack_from("<H", data, 48)[0]
    sections = [struct.unpack_from("<10I", data, headers + 40 * i) for i in range(count)]
    defined, undefined = set(), set()
    for s in sections:
        if s[1] != 2:
            continue
        names = sections[s[6]][4]
        for at in range(s[4], s[4] + s[5], 16):
            name, _, _, info, _, section = struct.unpack_from("<IIIBBH", data, at)
            if name and info >> 4:
                start = names + name
                (defined if section else undefined).add(data[start:data.index(b"\0", start)].decode())
    return defined, undefined, sum(s[5] for s in sections if s[1] == 8)


def commands():
    """The compile and link commands of the normal build, as templates."""
    text = subprocess.run(["ninja", "-t", "commands", "portable"], capture_output=True, text=True, check=True).stdout.splitlines()
    assembler = next(c for c in text if "mwasmarm" in c and "gba_actor.s" in c)
    compiler = next(c for c in text if "mwccarm" in c and "-lang=c++" in c)
    linker = next(c for c in text if "link_arm9.py" in c)
    compiler = re.sub(r"-lang=c\+\+.*? -DVERSION", "-lang=c++ -thumb -DVERSION", compiler)  # Thumb, so that it fits
    return assembler, compiler, linker


def execute(command):
    result = subprocess.run(command, capture_output=True, text=True)
    return result.returncode, (result.stdout + result.stderr).strip()


def build(build_dir, out, extra=None):
    """Returns the names that still have no C++ version although their assembly file is replaced. They are linked as traps."""
    assembler, compiler, linker = commands()
    objects_dir = out / "src"
    objects_dir.mkdir(parents=True, exist_ok=True)
    (out / "build").mkdir(exist_ok=True)  # the linker writes the binaries there
    sources = {p.name: p for p in SOURCES.glob("*.*")}
    if extra:
        sources.update({p.name: p for p in extra.glob("gba_*.*") if p.suffix in (".cpp", ".s")})
    lcf = (build_dir / "arm9.lcf").read_text()
    objects = (build_dir / "objects.txt").read_text().splitlines()
    ranges = DELINKS.read_text()
    units = re.findall(r"(?m)^ +(gba_\w+)\.o\(\.text\)$", lcf)  # in the order of their addresses
    files = {u: sorted(n for n in sources if n.endswith(".cpp") and re.match(rf"{u}(_\w+)?\.cpp$", n)) for u in units}
    bridges = sorted(n for n in sources if n.endswith(".s"))
    lost = {n for n in sources if n.endswith(".cpp")} - {n for v in files.values() for n in v}
    if lost:
        raise SystemExit(f"no assembly file for {', '.join(sorted(lost))}")

    # The assembly that is left, with the names that the bridges ask for
    renamed = {m for n in bridges for m in re.findall(r"\b(\w+)_asm\b", re.sub(r"(?m);.*$", "", sources[n].read_text()))}
    jobs = []
    for old in objects_dir.glob("gba_*.*"):  # of earlier builds; the tests see from the .s files which units are still assembly
        old.unlink()
    for unit in units:
        if not files[unit]:
            text = (ASSEMBLY / f"{unit}.s").read_text()
            if renamed:
                text = re.sub(r"\b(" + "|".join(sorted(renamed)) + r")\b", r"\1_asm", text)
            copy = objects_dir / f"{unit}.s"
            copy.write_text(text, newline="\n")
            jobs.append((copy, unit))
    jobs += [(sources[n], Path(n).stem) for n in bridges] + [(sources[n], Path(n).stem) for v in files.values() for n in v]

    def compile_one(job):
        source, stem = job
        source, target = str(source).replace("/", "\\"), str(objects_dir / stem).replace("/", "\\")
        if source.endswith(".s"):
            return execute(re.sub(r" -c \S+ -o \S+", lambda _: f" -c {source} -o {target}.o", assembler))
        return execute(re.sub(r" -c \S+ -o \S+.*", lambda _: f" -c {source} -o {objects_dir}", compiler))

    with ThreadPoolExecutor(3) as pool:
        failed = [(job[0], text) for job, (code, text) in zip(jobs, pool.map(compile_one, jobs)) if code]
    if failed:
        raise SystemExit("\n".join(f"{source}:\n{text}" for source, text in failed))

    # Object list
    def replace(name, new):
        found = [i for i, line in enumerate(objects) if re.search(rf'[\\/]gba[\\/]{name}\.o"$', line)]
        if len(found) != 1:
            raise SystemExit(f"{name}: not found in the object list")
        objects[found[0]:found[0] + 1] = [f'"{objects_dir / n}.o"' for n in new]

    for unit in units:
        replace(unit, [Path(n).stem for n in files[unit]] or [unit])
    objects += [f'"{objects_dir / Path(n).stem}.o"' for n in bridges]

    # Names without a C++ version
    used, have = set(), set()
    for line in objects:
        d, u, bss = symbols(Path(line.strip('"')))
        have |= d
        used |= u
        if bss and Path(line.strip('"')).parent == objects_dir:
            raise SystemExit(f"{line}: variables have no place in the portable build, only tables")
    known = set().union(*(symbols(build_dir / "src" / "gba" / f"{u}.o")[0] for u in units if files[u]))
    missing = sorted((used - have) & (known | {n + "_asm" for n in renamed}))
    (objects_dir / "stubs.s").write_text("    .text\n    .thumb\n" + "".join(
        f"    .global {n}\n    .type {n}, @function\n{n}:\n    .short 0xde00\n" for n in missing), newline="\n")
    if missing:
        code, text = compile_one((objects_dir / "stubs.s", "stubs"))
        if code:
            raise SystemExit(text)
        objects.append(f'"{objects_dir / "stubs"}.o"')
    (out / "missing.txt").write_text("".join(n + "\n" for n in missing), newline="\n")

    # Linker script: neighbours share their space
    first = True
    for section in (".text", ".data"):
        order = re.findall(rf"(?m)^ +(gba_\w+)\.o\({re.escape(section)}\)$", lcf)
        runs, run = [], []
        for unit in order + [None]:
            if unit and files[unit]:
                run.append(unit)
            elif run:
                runs.append(run)
                run = []
        for run in runs:
            m = re.search(rf"(?m)^src/gba/{run[-1]}\.s:\n(?:    .*\n)*?    {re.escape(section)}\s+start:0x\w+ end:0x(\w+)", ranges)
            names = [Path(n).stem for u in run for n in files[u]]
            if section == ".text":
                if first:
                    names += [Path(n).stem for n in bridges] + ["stubs"] * bool(missing)
                    first = False
                lines = [f"        {n}.o(.text)\n" for n in names]
            else:
                lines = [f"        {n}.o({s})\n" for n in names for s in (".rodata", ".data")]
            old = "".join(f"        {u}.o({section})\n" for u in run)
            if lcf.count(old) != 1:
                raise SystemExit(f"{run}: not found in the linker script")
            lcf = lcf.replace(old, "".join(lines) + f"        . = 0x{m[1]};\n")
    (out / "arm9.lcf").write_text(lcf, newline="\n")
    (out / "objects.txt").write_text("\n".join(objects) + "\n", newline="\n")
    linker = re.sub(r"\S+[\\/]arm9\.lcf", lambda _: str(out / "arm9.lcf"), linker)
    linker = re.sub(r"(@?)\S+[\\/]objects\.txt", lambda m: m[1] + str(out / "objects.txt"), linker)
    linker = re.sub(r"-o \S+", lambda _: f"-o {out / 'arm9.o'}", linker)
    code, text = execute(linker)
    if code:
        hint = "\nThe C++ and the bridges do not fit into the space of the assembly." if "backward" in text else ""
        raise SystemExit(text + hint)
    return missing


def rom(build_dir, out):
    """dsd would write these files into the folder of the normal build. The layout is the same, so its files are right here too."""
    missing = (out / "missing.txt").read_text().split()
    if missing:
        raise SystemExit(f"no C++ version yet: {' '.join(missing)}")
    for name in ("arm9", "itcm", "dtcm"):
        sizes = [(d / "build" / f"{name}.bin").stat().st_size for d in (build_dir, out)]
        if sizes[0] != sizes[1]:
            raise SystemExit(f"{name}.bin has {sizes[1]} bytes instead of {sizes[0]}")
    for source in (build_dir / "build").glob("*.yaml"):
        (out / "build" / source.name).write_text(source.read_text().replace("../../../extract/", "../../../../extract/"), newline="\n")


if __name__ == "__main__":
    paths = [Path(a) for a in sys.argv[2:]]
    if sys.argv[1] == "rom":
        rom(*paths)
    else:
        for name in build(*paths):
            print(f"no C++ version yet: {name}")
