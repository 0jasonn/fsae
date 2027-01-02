"""Building blocks of the tests in tools/portable_tests: a build with its symbols, and random memory for one case."""
import struct

from arm_cpu import Cpu

ENTITY = 0x80  # distance of the entities in objWorkPool that the tests use


class Image(Cpu):
    """One build with its symbols."""

    def __init__(self, folder):
        super().__init__(folder / "build")
        self.portable = False  # the build with the C++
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
        self.registers = {}  # number -> value, for assembly routines with arguments in other registers than r0 to r3
        self.hooks = {}   # name of a routine -> function(cpu, list of the calls so far), runs in its place in both builds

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
