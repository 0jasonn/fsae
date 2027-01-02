#!/usr/bin/env python3
"""Compares the C++ of src/gba/portable with the original assembly: portable_test.py [FILTER] [--dir DIR] [-n CASES] [-s SEED]

Needs both builds (`ninja` and `ninja portable`). Every routine runs in both of them with the same random arguments and memory, in
the interpreter tools/arm_cpu.py. The result, every byte written (except on the stack) and the calls to replaced routines have
to be the same. Instructions of the original routine that no case reached are listed.

The cases are in tools/portable_tests/*.py, TESTS = {"NAME": (generator, number of cases, compare r0)}, for "NAME:asm" with a list
of registers to leave out in the third place (those that the analysis names although no caller uses them). "NAME" is called like a C
function. "NAME:asm" is called like the assembly does it (NAME_asm in the portable build, if there is one): all registers and flags
that its assembly callers use afterwards (tools/asm_contract.py) have to be the same, and r4 to r11 if the original keeps them. "r1/ne"
in the third place leaves r1 out unless the zero flag is clear, "r1/stay" when the routine returns from its caller.

--dir DIR builds src/gba/portable with the files gba_*.cpp and gba_*.s of DIR on top into DIR/out, and also runs DIR/test_*.py.
Nothing outside DIR is changed."""
import argparse
import importlib.util
import os
import random
import sys
import time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from arm_cpu import Fault  # noqa: E402
from portable_case import Case, Image  # noqa: E402

BUILD = Path("build/eur")
LEAVE, STAY = "leave", "stay"  # results of a hook, see leave()
JUMPED = set()  # routines that are jumped to, with their return address on the stack; the test modules have such a set, too
JUMP = 0x023ff000  # free memory for push {lr}; bx r12


def load_tests(extra=None):
    tests = {}
    for path in sorted(Path(__file__).parent.glob("portable_tests/*.py")) + sorted(extra.glob("test_*.py") if extra else []):
        spec = importlib.util.spec_from_file_location("tests_" + path.stem, path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        tests.update(module.TESTS)
        JUMPED.update(getattr(module, "JUMPED", ()))
    return tests


def leave(cpu, result, name):
    """For hooks of routines that may return from their caller (PlCheckNewState). The hook returns LEAVE or STAY: the C form gives
    TRUE or FALSE then, the assembly form returns from the caller or normally."""
    if result not in (LEAVE, STAY):
        return
    if cpu.portable and not name.endswith("_asm"):
        cpu.r[0] = int(result == LEAVE)
    elif result == LEAVE:
        cpu.r[14] = cpu.read(cpu.r[13], 4)
        cpu.r[13] += 4


def run(cpu, name, case, returns, contract):
    """Everything that can be seen from outside after one call."""
    seen = []
    plain, assembly = name.removesuffix(":asm"), name.endswith(":asm")
    inner = lambda n: n + "_asm" if n + "_asm" in cpu.symbols else n
    # NAME and NAME_asm: C++ calls the one, the assembly the other
    def hook(function, called):
        def call(c):
            c.hooked = called
            leave(c, function(c, seen), called)
        return call
    cpu.hooks = {cpu.symbols[m] & ~1: hook(f, m) for n, f in case.hooks.items() for m in {n, inner(n)}}
    cpu.begin()
    for address, size, value in case.memory:
        cpu.write(address, size, value)
    saved = ()
    try:
        entry, registers = cpu.entry(inner(plain) if assembly else plain), case.registers
        if plain in JUMPED:
            cpu.write(JUMP, 4, 0x4760b500)
            entry, registers = JUMP | 1, {**registers, 12: entry}
        result = cpu.call(entry, *case.args, registers=registers, strict=not assembly)
        if assembly:
            flags = {"n": cpu.n, "z": cpu.z, "c": cpu.c, "v": cpu.v}
            outcome = {r: flags[r] if r in flags else cpu.r[int(r[1:])] for r in contract if "/" not in r}
            applies = {"ne": not cpu.z, "stay": not cpu.left}
            outcome.update({r: cpu.r[int(r[1:r.index("/")])] for r in contract if "/" in r and applies[r[r.index("/") + 1:]]})
            saved = tuple(cpu.r[4:12])
            if cpu.left:
                outcome["returns from the caller"] = True
        else:
            outcome = result if returns else None
    except Fault as e:
        outcome = str(e).split(" at ")[0]
    outcome = outcome, seen, cpu.changes(), saved
    cpu.undo()
    return outcome


def same(a, b, case):
    entry = [case.registers.get(i, 0xdead0000 + i) for i in range(4, 12)]
    return a[:3] == b[:3] and all(y in (x, e) for x, y, e in zip(a[3], b[3], entry))


def test(name, factor, seed, folder, extra, contract):
    """Compares one routine; returns the report and whether all cases agree."""
    original, portable = Image(BUILD), Image(folder)
    portable.portable = True
    generate, count, returns = load_tests(extra)[name]
    start, bad, stopped, first = time.time(), 0, 0, None
    total = max(1, int(count * factor))
    for i in range(total):
        case = Case(random.Random(f"{seed} {name} {i}"), original.symbols)
        generate(case)
        a, b = (run(image, name, case, returns, contract) for image in (original, portable))
        stopped += isinstance(a[0], str)
        if not same(a, b, case):
            bad += 1
            first = first or (i, a, b)
    lines = [f"{'FAIL' if bad else 'ok  '} {name}: {total - bad} of {total} cases the same"
             + (f", {stopped} stopped early" if stopped else "") + (f", compares {' '.join(contract) or 'memory'}" if name.endswith(":asm") else "")
             + f" ({time.time() - start:.1f} s)"]
    if first:
        i, a, b = first
        lines.append(f"  case {i}: original returns {a[0]!r}, C++ {b[0]!r}; calls {'the same' if a[1] == b[1] else (a[1], b[1])}")
        if a[3] != b[3]:
            lines.append(f"    r4 to r11: original {[hex(x) for x in a[3]]}, C++ {[hex(x) for x in b[3]]}")
        for address in sorted({at for at, _ in set(a[2].items()) ^ set(b[2].items())})[:10]:
            lines.append(f"    {address:#010x}: original {a[2].get(address)}, C++ {b[2].get(address)}")
    missed = [a for a in original.instructions(name.removesuffix(":asm")) if a not in original.visited]
    if missed:
        lines.append(f"  not reached in the original: {' '.join(f'{a:08x}' for a in missed[:12])}{' ...' if len(missed) > 12 else ''}")
    return "\n".join(lines), not bad


def stale_references(folder):
    """Calls and pointers outside the replaced files that still hold an old address, because the source has it as a number."""
    import re
    from asm_contract import Analysis
    original, new = Image(BUILD), Image(folder)
    ranges, found = [], []
    for unit in {p.name for p in (BUILD / "src" / "gba").glob("*.o")} - {p.with_suffix(".o").name for p in (folder / "src").glob("gba_*.s")}:
        m = re.search(rf"(?m)^src/gba/{unit[:-2]}\.s:\n(?:    .*\n)*?    \.text\s+start:(0x\w+) end:(0x\w+)",
                      Path("config/eur/arm9/delinks.txt").read_text())
        ranges.append((int(m[1], 16), int(m[2], 16)))
    inside = lambda a: any(low <= a < high for low, high in ranges)
    names = {}
    for name, value in new.symbols.items():
        names.setdefault(value & ~1, set()).add(name.removesuffix("_asm"))
    analysis = Analysis()
    for target, sites in analysis.calls.items():
        for site in sites:
            if inside(target) and not inside(site) and new.read(site, 4) == original.read(site, 4):
                if not names.get(target & ~1, set()) & set(analysis.names.get(target & ~1, ())):
                    found.append(f"call at {site:08x} to {target:08x}")
    for at in range(0x02004000, 0x02130000, 4):
        word = original.read(at, 4)
        if word & 1 and inside(word) and not inside(at) and new.read(at, 4) == word and (word & ~1) not in names:
            found.append(f"pointer at {at:08x} to {word & ~1:08x}")
    return found


def table_differences(folder):
    """Tables of the replaced files that have other contents in C++, by name, and the tables without a name there that they point to.
    Pointers have to lead to the same name or the same contents. Also returns how many were compared."""
    import re
    original, new = Image(BUILD), Image(folder)
    delinks, ranges = Path("config/eur/arm9/delinks.txt").read_text(), []
    for unit in {p.name for p in (BUILD / "src" / "gba").glob("*.o")} - {p.with_suffix(".o").name for p in (folder / "src").glob("gba_*.s")}:
        block = re.search(rf"(?m)^src/gba/{unit[:-2]}\.s:\n((?:    .*\n)*)", delinks)[1]
        ranges += [(int(a, 16), int(b, 16)) for a, b in re.findall(r"\.(?:data|rodata)\s+start:(0x\w+) end:(0x\w+)", block)]
    starts = sorted({v for v in original.symbols.values() if any(a <= v < b for a, b in ranges)} | {b for _, b in ranges})
    names = ({}, {})
    for image, known in zip((original, new), names):
        for name, value in image.symbols.items():
            known.setdefault(value & ~1, set()).add(name.removesuffix("_asm"))
    by_address = {v: n for n, v in original.symbols.items() if v in starts}
    todo = [(v, new.symbols[n]) for n, v in original.symbols.items() if v in starts and n in new.symbols and not n.startswith("$")]
    seen, found = set(), []
    while todo:
        a, b = todo.pop()
        if (a, b) in seen:
            continue
        seen.add((a, b))
        size = original.sizes.get(by_address.get(a)) or next(v for v in starts if v > a) - a
        step = 1 if size % 4 or a % 4 or b % 4 else 4
        for i in range(0, size, step):
            x, y = original.read(a + i, step), new.read(b + i, step)
            if step == 4 and x in by_address:
                todo.append((x, y))
            elif x != y and not (step == 4 and names[0].get(x & ~1, set()) & names[1].get(y & ~1, set())):
                found.append(f"{by_address.get(a, hex(a))} at +{i:#x}: original {x:#x}, C++ {y:#x}")
                break
    return found, len({a for a, _ in seen})


def contract_of(analysis, name, omit):
    """The registers and flags to compare for NAME:asm. omit: those to leave out; "r1/ne" and "r1/stay" leave r1 out except
    after "not equal", and except when the routine has not returned from its caller."""
    plain = name.removesuffix(":asm")
    found = ["r0"] if plain in JUMPED else analysis.contract(plain)
    conditions = {r.split("/")[0]: r for r in omit if "/" in r}
    return [r for r in found if r not in omit and r not in conditions] + list(conditions.values())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("filter", nargs="?", default="")
    parser.add_argument("--dir", type=Path, help="folder with files on top of src/gba/portable")
    parser.add_argument("-n", type=float, default=1, help="multiplies the number of cases")
    parser.add_argument("-s", type=int, default=1, help="seed")
    parser.add_argument("-j", type=int, default=max(1, (os.cpu_count() or 2) - 1), help="routines at the same time")
    args = parser.parse_args()
    if (BUILD / "build" / "arm9.bin").read_bytes() != Path("extract/eur/arm9/arm9.bin").read_bytes():
        raise SystemExit("The normal build is not exact, so there is nothing to compare with. Fix that first (ninja).")
    folder, good = BUILD / "portable", True
    if args.dir:
        import portable
        folder = args.dir / "out"
        missing = portable.build(BUILD, folder, args.dir)
        if missing:
            print(f"built; no C++ version yet: {' '.join(missing)}")
    tests = load_tests(args.dir)
    names = [n for n in tests if args.filter in n]
    contracts = {}
    if any(n.endswith(":asm") for n in names):
        from asm_contract import Analysis
        analysis = Analysis()
        contracts = {n: contract_of(analysis, n, tests[n][2]) for n in names if n.endswith(":asm")}
    with ProcessPoolExecutor(args.j) as pool:
        stale, tables = pool.submit(stale_references, folder), pool.submit(table_differences, folder)
        for job in [pool.submit(test, n, args.n, args.s, folder, args.dir, contracts.get(n, ())) for n in sorted(names, key=lambda n: -tests[n][1])]:
            report, agrees = job.result()
            print(report, flush=True)
            good &= agrees
        for line in stale.result():
            print(f"FAIL stale {line}")
            good = False
        different, count = tables.result()
        for line in different:
            print(f"FAIL table {line}")
            good = False
    print(f"{len(names)} routines and {count} tables: {'all the same' if good else 'NOT all the same'}")  # without this line the run did not finish
    return not good


if __name__ == "__main__":
    sys.exit(main())
