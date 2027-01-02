#!/usr/bin/env python3
"""Compares the C++ of src/gba/portable with the original assembly: portable_test.py [FILTER] [--dir DIR] [-n CASES] [-s SEED]

Needs both builds (`ninja` and `ninja portable`). Every routine runs in both of them with the same random arguments and memory, in
the interpreter tools/arm_cpu.py. The result, every byte written (except on the stack) and the calls to replaced routines have
to be the same. Instructions of the original routine that no case reached are listed.

The cases are in tools/portable_tests/*.py, TESTS = {"NAME": (generator, number of cases, compare r0)}, for "NAME:asm" with a list
of registers to leave out in the third place (those that the analysis names although no caller uses them). "NAME" is called like a C
function. "NAME:asm" is called like the assembly does it (NAME_asm in the portable build, if there is one): all registers and flags
that its assembly callers use afterwards (tools/asm_contract.py) have to be the same, and r4 to r11 if the original keeps them.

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


def load_tests(extra=None):
    tests = {}
    for path in sorted(Path(__file__).parent.glob("portable_tests/*.py")) + sorted(extra.glob("test_*.py") if extra else []):
        spec = importlib.util.spec_from_file_location("tests_" + path.stem, path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        tests.update(module.TESTS)
    return tests


def run(cpu, name, case, returns, contract):
    """Everything that can be seen from outside after one call."""
    seen = []
    plain, assembly = name.removesuffix(":asm"), name.endswith(":asm")
    inner = lambda n: n + "_asm" if n + "_asm" in cpu.symbols else n
    # NAME and NAME_asm: C++ calls the one, the assembly the other
    cpu.hooks = {cpu.symbols[m] & ~1: (lambda c, f=f: f(c, seen)) for n, f in case.hooks.items() for m in {n, inner(n)}}
    cpu.begin()
    for address, size, value in case.memory:
        cpu.write(address, size, value)
    saved = ()
    try:
        result = cpu.call(cpu.entry(inner(plain) if assembly else plain), *case.args, registers=case.registers, strict=not assembly)
        if assembly:
            flags = {"n": cpu.n, "z": cpu.z, "c": cpu.c, "v": cpu.v}
            outcome = {r: flags[r] if r in flags else cpu.r[int(r[1:])] for r in contract}
            saved = tuple(cpu.r[4:12])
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
        contracts = {n: [r for r in analysis.contract(n.removesuffix(":asm")) if r not in tests[n][2]] for n in names if n.endswith(":asm")}
    with ProcessPoolExecutor(args.j) as pool:
        stale = pool.submit(stale_references, folder)
        for job in [pool.submit(test, n, args.n, args.s, folder, args.dir, contracts.get(n, ())) for n in sorted(names, key=lambda n: -tests[n][1])]:
            report, agrees = job.result()
            print(report, flush=True)
            good &= agrees
        for line in stale.result():
            print(f"FAIL stale {line}")
            good = False
    print(f"{len(names)} routines: {'all the same' if good else 'NOT all the same'}")  # without this line the run did not finish
    return not good


if __name__ == "__main__":
    sys.exit(main())
