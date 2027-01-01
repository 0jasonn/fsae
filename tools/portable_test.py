#!/usr/bin/env python3
"""Compares the C++ of src/gba/portable with the original assembly: portable_test.py [FILTER] [-n CASES] [-s SEED]

Needs both builds (`ninja` and `ninja portable`). Every routine runs in both of them with the same random arguments and memory, in
the interpreter tools/arm_cpu.py. The result, every byte written (except on the stack) and the calls to replaced routines have
to be the same. Coverage is counted in the original routine: instructions that no case reached are listed."""
import argparse
import os
import random
import struct
import sys
import time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from arm_cpu import MASK, Cpu, Fault  # noqa: E402

BUILD = Path("build/eur")
ENTITY = 0x80  # distance of the entities in objWorkPool


class Image(Cpu):
    """One build with its symbols."""

    def __init__(self, folder):
        super().__init__(folder / "build")
        data = (folder / "arm9.o").read_bytes()
        headers, = struct.unpack_from("<I", data, 32)
        count = struct.unpack_from("<H", data, 48)[0]
        sections = [struct.unpack_from("<10I", data, headers + 40 * i) for i in range(count)]
        table = next(s for s in sections if s[1] == 2)
        names = sections[table[6]][4]
        self.symbols, self.sizes, self.modes = {}, {}, {}
        for at in range(table[4], table[4] + table[5], 16):
            name, value, size, _, _, section = struct.unpack_from("<IIIBBH", data, at)
            name = data[names + name:data.index(b"\0", names + name)].decode()
            if section and name in ("$a", "$t", "$d"):
                self.modes[value] = name
            elif section and name:
                self.symbols[name] = value
                self.sizes[name] = size

    def entry(self, name):
        """Address of a function with the Thumb bit."""
        value = self.symbols[name]
        mode = max((a for a in self.modes if a <= value), default=None)
        return value & ~1 | (value & 1 or self.modes.get(mode) == "$t")

    def instructions(self, name):
        """Addresses of the instructions from a routine to the next one, without its constants and padding."""
        start = self.symbols[name] & ~1
        end = min(a for a in self.symbols.values() if a > start + 1)
        mode, out = max((a for a in self.modes if a <= start), default=None), []
        at, mode = start, self.modes.get(mode)
        while at < end:
            mode = self.modes.get(at, mode)
            size = 2 if mode == "$t" else 4
            value = self.read(at, size)
            if mode != "$d" and value != 0:
                out.append(at)
            at += size
        return out


class Case:
    """Random memory that both builds get."""

    def __init__(self, rng, symbols):
        self.rng = rng
        self.symbols = symbols
        self.memory = []  # (address, size, value)
        self.args = ()
        self.hooks = {}   # name of a routine -> function(cpu, arguments seen so far), see hit_test()

    def put(self, address, value, size=4):
        if isinstance(address, str):
            address = self.symbols[address]
        self.memory.append((address, size, value))

    def entity(self, number):
        return self.symbols["objWorkPool"] + number * ENTITY

    def fill_entity(self, number, near=(0x200, 0x200)):
        """A random entity that is likely to get far in the collision checks."""
        rng, at = self.rng, self.entity(number)
        for i in range(0, ENTITY, 4):
            self.put(at + i, rng.getrandbits(32))
        self.put(at + 0x08, rng.choice((1, 1, 3, 3, 4, 6, rng.randrange(10))), 1)
        for axis, offset in ((0, 0x32), (1, 0x36)):
            self.put(at + offset, near[axis] + rng.choice((0, rng.randint(-20, 20), rng.choice((-0x39, -0x38, 0x38, 0x39)),
                                                                     rng.randint(-300, 300))) & 0xffff, 2)
        self.put(at + 0x3a, rng.choice((0, 0, rng.randint(-20, 20))), 2)
        self.put(at + 0x3c, rng.choice((0x80, 0x80, 0x80, 0xc0, 0x00)) | rng.randrange(0x40), 1)
        self.put(at + 0x3d, rng.choice((0, 0, 0, rng.randrange(256))), 1)
        self.put(at + 0x43, rng.choice((0, 0, rng.randrange(256))), 1)
        self.put(at + 0x50, rng.choice((0x4000, 0x8000, 0xc000, 0xc000, 0)) | rng.randrange(4), 2)
        self.put(at + 0x5c, rng.choice((0xffff, rng.getrandbits(16))), 2)
        self.put(at + 0x48, rng.choice((self.symbols["plHitbox"], self.symbols["defaultHitbox"])))

    def check_list(self, entities, slots, free_slots):
        """The ring of collision slots with random candidates."""
        rng, first = self.rng, self.symbols["checkSlots"]
        order = rng.sample(range(16), slots)
        self.put("checkListHead", first + order[0] * 0x90 if slots else 0)
        for i, slot in enumerate(order):
            at = first + slot * 0x90
            self.put(at, first + order[i - 1] * 0x90)
            self.put(at + 4, first + order[(i + 1) % slots] * 0x90)
            self.put(at + 8, 0 if free_slots and rng.random() < 0.15 else self.entity(rng.randrange(entities)))
            self.put(at + 0xc, rng.choice((0, 1, 2, rng.randrange(33), 31, 32)), 1)
            for k in range(32):
                self.put(at + 0x10 + 4 * k, self.entity(rng.randrange(entities)))


def hit_test(seed, slots):
    """Stands in for HitTestPairCore: a random answer, and the changes a hit handler could make to the two entities and, when it
    removes an object from the check, to a slot."""
    def run(cpu, seen):
        a, b = cpu.r[4], cpu.r[5]
        rng = random.Random(f"{seed} {a} {b} {len(seen)}")
        seen.append((a, b))
        for at in (a, b):
            for offset in (0x08, 0x3c, 0x3d, 0x40, 0x43):
                if rng.random() < 0.2:
                    cpu.write(at + offset, 1, rng.randrange(256))
        if rng.random() < 0.1:
            cpu.write(slots + rng.randrange(16) * 0x90 + 0xc, 1, rng.choice((0, 5)))
        cpu.r[:4] = [rng.choice((0, 1, 2))] + [rng.getrandbits(32) for _ in range(3)]
        cpu.r[12] = rng.getrandbits(32)
    return run


# One generator of random cases for each routine

def check_hit_pairs(case):
    for i in range(8):
        case.fill_entity(i)
    case.check_list(8, case.rng.choice((0, 1, 2, 5)), False)
    case.hooks["HitTestPairCore"] = hit_test(case.rng.random(), case.symbols["checkSlots"])


def check_hits(case):
    """The whole check with the real hit test and its handlers."""
    for i in range(8):
        case.fill_entity(i)
    case.check_list(8, case.rng.choice((1, 2, 4)), False)
    case.put("gameState", case.rng.getrandbits(32))


def regist_check_target(case):
    near = case.rng.choice(((0x200, 0x200), (0x200, 0x200), (0x10, 0x8000), (0x8000, 0xfff8)))  # also where the sign changes
    for i in range(6):
        case.fill_entity(i, near)
    case.check_list(6, case.rng.choice((0, 1, 3, 8, 16)), True)
    case.args = (case.entity(case.rng.randrange(6)),)


def random_number(case):
    case.put("randomSeed", case.rng.choice((0, 1, MASK, case.rng.getrandbits(32))))


def divide(case):
    rng = case.rng
    case.args = tuple(rng.choice((0, 1, rng.getrandbits(8), rng.getrandbits(16), rng.getrandbits(32), MASK, 1 << rng.randrange(32)))
                      for _ in range(2))


def queue_dma(case):
    rng = case.rng
    half = rng.randrange(2)
    case.put("drawBufferIndex", half * rng.choice((1, 1, 0xff)), 1)
    case.put("mdmaQueueWritePtr", case.symbols["mdmaQueue"] + half * 0x100 + rng.choice((rng.randrange(0x100), rng.randint(0xec, 0xff))))
    case.args = (rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(16))


def count_bits(case):
    case.args = (case.rng.choice((0, MASK, case.rng.getrandbits(32), 1 << case.rng.randrange(32))),)


def first_clear_bit(case):
    rng = case.rng
    case.args = (rng.choice((0, 0xffff, rng.getrandbits(16), 0xffff ^ 1 << rng.randrange(16), (1 << rng.randrange(17)) - 1)),)


def read_bit(case):
    at = case.entity(0)
    for i in range(8):
        case.put(at + 4 * i, case.rng.getrandbits(32))
    case.args = (at, case.rng.randrange(256))


TESTS = {  # routine: (generator, cases, the result counts)
    "CheckHitPairs": (check_hit_pairs, 400, False),
    "CheckHits": (check_hits, 300, False),
    "_Z17RegistCheckTargetP9OBJ_WORK_": (regist_check_target, 1500, False),
    "_Z6Randomv": (random_number, 1000, True),
    "GbaUDiv": (divide, 1500, True),
    "_Z8QueueDmamPvt": (queue_dma, 1000, False),
    "_Z9CountBitsm": (count_bits, 1000, True),
    "FindFirstClearBit": (first_clear_bit, 1000, True),
    "_Z7ReadBitPKhi": (read_bit, 1000, True),
}


def run(cpu, name, case, returns):
    """Everything that can be seen from outside after one call."""
    seen = []
    cpu.hooks = {cpu.symbols[n]: (lambda c, f=f: f(c, seen)) for n, f in case.hooks.items()}
    cpu.begin()
    for address, size, value in case.memory:
        cpu.write(address, size, value)
    try:
        result = cpu.call(cpu.entry(name), *case.args)
        outcome = result if returns else None
    except Fault as e:
        outcome = str(e).split(" at ")[0]
    outcome = outcome, seen, cpu.changes()
    cpu.undo()
    return outcome


def test(name, factor, seed):
    """Compares one routine; returns the report and whether all cases agree."""
    original, portable = Image(BUILD), Image(BUILD / "portable")
    generate, count, returns = TESTS[name]
    start, bad, stopped, first = time.time(), 0, 0, None
    total = max(1, int(count * factor))
    for i in range(total):
        case = Case(random.Random(f"{seed} {name} {i}"), original.symbols)
        generate(case)
        a, b = run(original, name, case, returns), run(portable, name, case, returns)
        stopped += isinstance(a[0], str)
        if a != b:
            bad += 1
            first = first or (i, a, b)
    lines = [f"{'FAIL' if bad else 'ok  '} {name}: {total - bad} of {total} cases the same"
             + (f", {stopped} stopped early" if stopped else "") + f" ({time.time() - start:.1f} s)"]
    if first:
        i, a, b = first
        lines.append(f"  case {i}: original returns {a[0]!r}, C++ {b[0]!r}; calls {'the same' if a[1] == b[1] else (a[1], b[1])}")
        for address in sorted({at for at, _ in set(a[2].items()) ^ set(b[2].items())})[:10]:
            lines.append(f"    {address:#010x}: original {a[2].get(address)}, C++ {b[2].get(address)}")
    missed = [a for a in original.instructions(name) if a not in original.visited]
    if missed:
        lines.append(f"  not reached in the original: {' '.join(f'{a:08x}' for a in missed[:12])}{' ...' if len(missed) > 12 else ''}")
    return "\n".join(lines), not bad


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("filter", nargs="?", default="")
    parser.add_argument("-n", type=float, default=1, help="multiplies the number of cases")
    parser.add_argument("-s", type=int, default=1, help="seed")
    parser.add_argument("-j", type=int, default=max(1, (os.cpu_count() or 2) - 1), help="routines at the same time")
    args = parser.parse_args()
    good = True
    with ProcessPoolExecutor(args.j) as pool:
        for job in [pool.submit(test, name, args.n, args.s) for name in TESTS if args.filter in name]:
            report, same = job.result()
            print(report, flush=True)
            good &= same
    return not good


if __name__ == "__main__":
    sys.exit(main())
