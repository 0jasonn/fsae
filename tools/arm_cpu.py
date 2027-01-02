"""A small ARMv5TE interpreter (ARM and Thumb) for comparing two builds of the ARM9 code, see tools/portable_test.py.

It runs single functions, not the game: no interrupts, no hardware (I/O, palette, video and OAM memory are plain memory), no
coprocessor. An instruction it does not know stops the run with a Fault."""
import struct

MASK = 0xffffffff
RETURN = 0xfffffff0  # return address that ends a call
CALLER = 0xffffffe0  # return address of the caller, for assembly routines that return from there
MAIN, MAIN_SIZE = 0x02000000, 0x400000
DTCM, DTCM_SIZE = 0x02fe0000, 0x4000
ITCM, ITCM_SIZE = 0x01ff8000, 0x8000
STACK = DTCM + 0x3c00


class Fault(Exception):
    pass


def signed(value, bits=32):
    return value - (1 << bits) if value >> (bits - 1) & 1 else value


class Cpu:
    def __init__(self, folder):
        """folder holds arm9.bin, itcm.bin and dtcm.bin of a build."""
        self.main = bytearray(MAIN_SIZE)
        self.itcm = bytearray(ITCM_SIZE)
        self.dtcm = bytearray(DTCM_SIZE)
        for memory, name, offset in ((self.main, "arm9", 0x4000), (self.itcm, "itcm", 0), (self.dtcm, "dtcm", 0)):
            data = (folder / f"{name}.bin").read_bytes()
            memory[offset:offset + len(data)] = data
        self.other = {}
        self.hooks = {}  # address -> function(cpu), runs instead of the code there
        self.old = {}    # address -> byte before the first write since begin()
        self.r = [0] * 16
        self.n = self.z = self.c = self.v = 0
        self.thumb = False
        self.steps = 0
        self.visited = set()  # addresses of the instructions that ran

    # Memory

    def locate(self, address, size):
        if MAIN <= address <= MAIN + MAIN_SIZE - size:
            return self.main, address - MAIN
        if DTCM <= address <= DTCM + DTCM_SIZE - size:
            return self.dtcm, address - DTCM
        if ITCM <= address <= ITCM + ITCM_SIZE - size:
            return self.itcm, address - ITCM
        region = address >> 24
        if 4 <= region <= 7:
            if region not in self.other:
                self.other[region] = bytearray(0x1000000)
            return self.other[region], address & 0xffffff
        raise Fault(f"access to {address:#010x}")

    def read(self, address, size):
        memory, i = self.locate(address, size)
        return int.from_bytes(memory[i:i + size], "little")

    def write(self, address, size, value):
        address &= ~(size - 1)
        memory, i = self.locate(address, size)
        for k in range(size):
            self.old.setdefault(address + k, memory[i + k])
        memory[i:i + size] = (value & ((1 << 8 * size) - 1)).to_bytes(size, "little")

    def load_word(self, address):
        value = self.read(address & ~3, 4)
        turn = (address & 3) * 8
        return (value >> turn | value << (32 - turn)) & MASK if turn else value

    def changes(self, ignore=(DTCM, DTCM + DTCM_SIZE)):
        """Bytes that are different from begin(), without the stack."""
        out = {}
        for address, old in self.old.items():
            if not ignore[0] <= address < ignore[1]:
                new = self.read(address, 1)
                if new != old:
                    out[address] = new
        return out

    def begin(self):
        self.old = {}

    def undo(self):
        for address, old in self.old.items():
            memory, i = self.locate(address, 1)
            memory[i] = old
        self.old = {}

    # Calls

    def call(self, address, *args, limit=200000, registers=None, strict=True):
        """Calls a function (bit 0 set: Thumb) and returns r0. The other registers hold junk. registers: more values by number,
        for assembly routines. strict: r4 to r11 have to survive. Without strict the routine may also return from its caller, which has
        pushed nothing but lr; self.left tells."""
        keep = [0xdead0000 + i for i in range(4, 12)]
        self.r = [0x0bad0000 + i for i in range(4)] + keep + [0x0bad000c, STACK, RETURN, 0]
        for i, arg in enumerate(args):
            self.r[i] = arg & MASK
        for i, value in (registers or {}).items():
            self.r[i] = value & MASK
        keep = self.r[4:12]
        self.steps = 0
        self.write(STACK, 4, CALLER)
        self.jump(address)
        while self.r[15] != RETURN and (strict or self.r[15] != CALLER):
            self.step()
            self.steps += 1
            if self.steps > limit:
                raise Fault("does not return")
        self.left = self.r[15] == CALLER
        if self.r[13] != STACK + 4 * self.left or strict and self.r[4:12] != keep:
            raise Fault("r4 to r11 or the stack pointer are not restored")
        return self.r[0]

    def jump(self, address):
        """bx: bit 0 selects Thumb."""
        if address in (RETURN, CALLER):
            self.r[15] = address
            return
        self.thumb = bool(address & 1)
        self.r[15] = address & ~1 if self.thumb else address & ~3

    def step(self):
        pc = self.r[15]
        self.visited.add(pc)
        hook = self.hooks.get(pc)
        if hook:
            hook(self)
            self.jump(self.r[14])
        elif self.thumb:
            op = self.read(pc, 2)
            self.r[15] = pc + 2
            self.step_thumb(pc, op)
        else:
            op = self.read(pc, 4)
            self.r[15] = pc + 4
            if self.condition(op >> 28, op):
                self.step_arm(pc, op)

    def condition(self, code, op=0):
        n, z, c, v = self.n, self.z, self.c, self.v
        if code == 15:
            return op >> 25 == 0b1111101  # blx label
        result = (z, c, n, v, c and not z, n == v, not z and n == v, True)[code >> 1]
        return bool(result) != bool(code & 1) if code < 14 else True

    # Arithmetic

    def nz(self, value):
        self.n = value >> 31
        self.z = int(value == 0)
        return value

    def add(self, a, b, carry, flags):
        total = a + b + carry
        value = total & MASK
        if flags:
            self.nz(value)
            self.c = total >> 32
            self.v = (~(a ^ b) & (a ^ value)) >> 31 & 1
        return value

    def shift(self, kind, value, amount):
        """Shift by a register amount (0 to 255); returns the value and the carry."""
        if amount == 0:
            return value, self.c
        if kind == 0:
            return (value << amount & MASK, value >> (32 - amount) & 1) if amount <= 32 else (0, 0)
        if kind == 1:
            return (value >> amount, value >> (amount - 1) & 1) if amount <= 32 else (0, 0)
        if kind == 2:
            amount = min(amount, 32)
            return signed(value) >> amount & MASK, signed(value) >> (amount - 1) & 1
        amount &= 31
        value = (value >> amount | value << (32 - amount)) & MASK if amount else value
        return value, value >> 31

    def shift_immediate(self, kind, value, amount):
        if amount == 0 and kind in (1, 2):
            amount = 32
        elif amount == 0 and kind == 3:  # rrx
            return self.c << 31 | value >> 1, value & 1
        return self.shift(kind, value, amount)

    def data(self, code, a, b, carry, flags):
        """The 16 ARM data processing operations; returns None for the ones that only set flags."""
        if code in (0, 1, 8, 9, 12, 13, 14, 15):
            value = {0: a & b, 1: a ^ b, 8: a & b, 9: a ^ b, 12: a | b, 13: b, 14: a & ~b, 15: ~b & MASK}[code]
            if flags:
                self.nz(value)
                self.c = carry
        else:
            x, y, extra = {2: (a, b ^ MASK, 1), 3: (b, a ^ MASK, 1), 4: (a, b, 0), 5: (a, b, self.c),
                           6: (a, b ^ MASK, self.c), 7: (b, a ^ MASK, self.c), 10: (a, b ^ MASK, 1), 11: (a, b, 0)}[code]
            value = self.add(x, y, extra, flags)
        return None if 8 <= code <= 11 else value

    # ARM

    def reg(self, i, pc):
        return pc + 8 if i == 15 else self.r[i]

    def set(self, i, value):
        if i == 15:
            self.r[15] = value & ~3
        else:
            self.r[i] = value & MASK

    def step_arm(self, pc, op):
        r = self.r
        if op >> 28 == 15:  # blx label
            r[14] = pc + 4
            self.jump((pc + 8 + (signed(op & 0xffffff, 24) << 2) + (op >> 23 & 2) & MASK) | 1)
            return
        rn, rd, rs, rm = op >> 16 & 15, op >> 12 & 15, op >> 8 & 15, op & 15
        group = op >> 25 & 7
        if group == 5:  # b, bl
            if op >> 24 & 1:
                r[14] = pc + 4
            r[15] = pc + 8 + (signed(op & 0xffffff, 24) << 2) & MASK
        elif group == 4:
            self.block(pc, op)
        elif group in (2, 3):
            if group == 3 and op & 0x10:
                raise Fault(f"undefined instruction {op:08x} at {pc:#x}")
            offset = op & 0xfff if group == 2 else self.shift_immediate(op >> 5 & 3, self.reg(rm, pc), op >> 7 & 31)[0]
            address, back = self.address(op, rn, offset, pc)
            if op >> 20 & 1:
                value = self.read(address, 1) if op >> 22 & 1 else self.load_word(address)
                if back is not None:
                    r[rn] = back
                if rd == 15:
                    self.jump(value)
                else:
                    r[rd] = value
            else:
                value = pc + 12 if rd == 15 else r[rd]
                self.write(address, 1 if op >> 22 & 1 else 4, value)
                if back is not None:
                    r[rn] = back
        elif group == 0 and op & 0x90 == 0x90:
            self.multiply_or_half(pc, op, rn, rd, rs, rm)
        elif group == 0 and op & 0x01900000 == 0x01000000:
            self.misc(pc, op, rn, rd, rs, rm)
        elif group <= 1:
            code, flags = op >> 21 & 15, op >> 20 & 1
            if group == 1:
                turn = op >> 7 & 30
                b = op & 0xff
                b = (b >> turn | b << (32 - turn)) & MASK if turn else b
                carry = b >> 31 if turn else self.c
                extra = 0
            elif op & 0x10:
                extra = 4
                b, carry = self.shift(op >> 5 & 3, self.reg(rm, pc) + (4 if rm == 15 else 0), r[rs] & 0xff)
            else:
                extra = 0
                b, carry = self.shift_immediate(op >> 5 & 3, self.reg(rm, pc), op >> 7 & 31)
            if flags and rd == 15 and not 8 <= code <= 11:
                raise Fault(f"exception return at {pc:#x}")
            value = self.data(code, self.reg(rn, pc) + (extra if rn == 15 else 0), b, carry, flags)
            if value is not None:
                self.set(rd, value)
        else:
            raise Fault(f"unknown instruction {op:08x} at {pc:#x}")

    def address(self, op, rn, offset, pc):
        """Address of a load or store and the value written back to rn (or None)."""
        base = self.reg(rn, pc)
        moved = (base + offset if op >> 23 & 1 else base - offset) & MASK
        if op >> 24 & 1:
            return moved, moved if op >> 21 & 1 else None
        return base, moved

    def block(self, pc, op):
        r = self.r
        if op >> 22 & 1:
            raise Fault(f"user mode block transfer at {pc:#x}")
        rn = op >> 16 & 15
        regs = [i for i in range(16) if op >> i & 1]
        base = r[rn]
        up, before = op >> 23 & 1, op >> 24 & 1
        end = base + 4 * len(regs) if up else base - 4 * len(regs)
        address = (base if up else end) + (4 if before == up else 0)
        if op >> 20 & 1:
            values = [self.read(address + 4 * k & ~3, 4) for k in range(len(regs))]
            if op >> 21 & 1:
                r[rn] = end & MASK
            for i, value in zip(regs, values):
                if i == 15:
                    self.jump(value)
                else:
                    r[i] = value
        else:
            for k, i in enumerate(regs):
                self.write(address + 4 * k, 4, pc + 12 if i == 15 else r[i])
            if op >> 21 & 1:
                r[rn] = end & MASK

    def multiply_or_half(self, pc, op, rn, rd, rs, rm):
        r = self.r
        kind = op >> 5 & 3
        if kind:  # half words, signed bytes, double words
            offset = (op >> 4 & 0xf0 | op & 15) if op >> 22 & 1 else r[rm]
            address, back = self.address(op, rn, offset, pc)
            if op >> 20 & 1:
                size = 1 if kind == 2 else 2
                value = self.read(address & ~(size - 1), size)
                if back is not None:
                    r[rn] = back
                r[rd] = (signed(value, 8 * size) & MASK) if kind > 1 else value
            elif kind == 1:
                self.write(address, 2, r[rd])
                if back is not None:
                    r[rn] = back
            else:
                if kind == 2:
                    values = self.read(address, 4), self.read(address + 4, 4)
                else:
                    self.write(address, 4, r[rd])
                    self.write(address + 4, 4, r[rd + 1])
                if back is not None:
                    r[rn] = back
                if kind == 2:
                    r[rd], r[rd + 1] = values
        elif op >> 23 & 31 == 0:  # mul, mla
            value = r[rm] * r[rs] + (r[rd] if op >> 21 & 1 else 0) & MASK
            r[rn] = value
            if op >> 20 & 1:
                self.nz(value)
        elif op >> 23 & 31 == 1:  # umull, umlal, smull, smlal
            a, b = (signed(r[rm]), signed(r[rs])) if op >> 22 & 1 else (r[rm], r[rs])
            value = a * b + ((r[rn] << 32 | r[rd]) if op >> 21 & 1 else 0) & (1 << 64) - 1
            r[rd], r[rn] = value & MASK, value >> 32
            if op >> 20 & 1:
                self.n, self.z = value >> 63, int(value == 0)
        elif op & 0x0fb00ff0 == 0x01000090:  # swp, swpb
            size = 1 if op >> 22 & 1 else 4
            value = self.read(r[rn], 1) if size == 1 else self.load_word(r[rn])
            self.write(r[rn], size, r[rm])
            r[rd] = value
        else:
            raise Fault(f"unknown instruction {op:08x} at {pc:#x}")

    def misc(self, pc, op, rn, rd, rs, rm):
        r = self.r
        kind, code = op >> 4 & 15, op >> 21 & 3
        if kind == 1 and code == 1:
            self.jump(r[rm])
        elif kind == 3 and code == 1:
            target = r[rm]
            r[14] = pc + 4
            self.jump(target)
        elif kind == 1 and code == 3:
            r[rd] = 32 - r[rm].bit_length()
        elif kind & 9 == 8:  # signed 16 bit multiplications
            b = signed(r[rs] >> 16 if kind & 4 else r[rs] & 0xffff, 16)
            if code == 1:
                value = signed(r[rm]) * b >> 16
                value += 0 if kind & 2 else signed(r[rd])
                r[rn] = value & MASK
            else:
                value = signed(r[rm] >> 16 if kind & 2 else r[rm] & 0xffff, 16) * b
                if code == 0:
                    r[rn] = value + r[rd] & MASK
                elif code == 3:
                    r[rn] = value & MASK
                else:
                    value = value + (r[rn] << 32 | r[rd]) & (1 << 64) - 1
                    r[rd], r[rn] = value & MASK, value >> 32
        elif kind == 0 and not code & 1:
            r[rd] = self.n << 31 | self.z << 30 | self.c << 29 | self.v << 28 | 0x1f
        elif kind == 0:
            if op >> 19 & 1 and not op >> 22 & 1:
                self.n, self.z, self.c, self.v = (r[rm] >> i & 1 for i in (31, 30, 29, 28))
        else:
            raise Fault(f"unknown instruction {op:08x} at {pc:#x}")

    # Thumb

    def step_thumb(self, pc, op):
        r = self.r
        top = op >> 13
        d, s, m = op & 7, op >> 3 & 7, op >> 6 & 7
        if top == 0:
            if op >> 11 == 3:
                b = m if op >> 10 & 1 else r[m]
                r[d] = self.add(r[s], b ^ MASK, 1, True) if op >> 9 & 1 else self.add(r[s], b, 0, True)
            else:
                value, carry = self.shift_immediate(op >> 11 & 3, r[s], op >> 6 & 31)
                r[d] = self.nz(value)
                self.c = carry
        elif top == 1:
            d, b = op >> 8 & 7, op & 0xff
            value = self.data((13, 10, 4, 2)[op >> 11 & 3], r[d], b, self.c, True)
            if value is not None:
                r[d] = value
        elif op >> 10 == 16:
            code = op >> 6 & 15
            if code in (2, 3, 4, 7):
                value, self.c = self.shift({2: 0, 3: 1, 4: 2, 7: 3}[code], r[d], r[s] & 0xff)
                r[d] = self.nz(value)
            elif code == 9:
                r[d] = self.add(0, r[s] ^ MASK, 1, True)
            elif code == 13:
                r[d] = self.nz(r[d] * r[s] & MASK)
            else:
                value = self.data({0: 0, 1: 1, 5: 5, 6: 6, 8: 8, 10: 10, 11: 11, 12: 12, 14: 14, 15: 15}[code], r[d], r[s], self.c, True)
                if value is not None:
                    r[d] = value
        elif op >> 10 == 17:
            d, s = op >> 4 & 8 | op & 7, op >> 3 & 15
            value = pc + 4 if s == 15 else r[s]
            code = op >> 8 & 3
            if code == 3:
                if op >> 7 & 1:
                    r[14] = pc + 3
                self.jump(value if s != 15 else value & ~3)
            elif code == 1:
                self.add(pc + 4 if d == 15 else r[d], value ^ MASK, 1, True)
            else:
                value = value if code == 2 else (pc + 4 if d == 15 else r[d]) + value & MASK
                r[d] = value & ~1 if d == 15 else value
        elif op >> 11 == 9:
            r[op >> 8 & 7] = self.read((pc + 4 & ~3) + (op & 0xff) * 4, 4)
        elif op >> 12 == 5:
            address = r[s] + r[m] & MASK
            code = op >> 9 & 7
            if code < 3:
                self.write(address, (4, 2, 1)[code], r[d])
            elif code == 4:
                r[d] = self.load_word(address)
            else:
                size = {3: 1, 5: 2, 6: 1, 7: 2}[code]
                value = self.read(address & ~(size - 1), size)
                r[d] = signed(value, 8 * size) & MASK if code in (3, 7) else value
        elif top == 3:
            byte, offset = op >> 12 & 1, op >> 6 & 31
            address = r[s] + (offset if byte else offset * 4) & MASK
            if op >> 11 & 1:
                r[d] = self.read(address, 1) if byte else self.load_word(address)
            else:
                self.write(address, 1 if byte else 4, r[d])
        elif op >> 12 == 8:
            address = r[s] + (op >> 6 & 31) * 2 & MASK
            if op >> 11 & 1:
                r[d] = self.read(address & ~1, 2)
            else:
                self.write(address, 2, r[d])
        elif op >> 12 == 9:
            address = r[13] + (op & 0xff) * 4
            if op >> 11 & 1:
                r[op >> 8 & 7] = self.load_word(address)
            else:
                self.write(address, 4, r[op >> 8 & 7])
        elif op >> 12 == 10:
            r[op >> 8 & 7] = (r[13] if op >> 11 & 1 else pc + 4 & ~3) + (op & 0xff) * 4
        elif op >> 8 == 0xb0:
            r[13] += -(op & 0x7f) * 4 if op >> 7 & 1 else (op & 0x7f) * 4
        elif op >> 9 in (0x5a, 0x5e):
            regs = [i for i in range(8) if op >> i & 1]
            if op >> 11 & 1:
                values = [self.read(r[13] + 4 * k, 4) for k in range(len(regs) + (op >> 8 & 1))]
                for i, value in zip(regs, values):
                    r[i] = value
                r[13] += 4 * len(values)
                if op >> 8 & 1:
                    self.jump(values[-1])
            else:
                regs += [14] if op >> 8 & 1 else []
                r[13] -= 4 * len(regs)
                for k, i in enumerate(regs):
                    self.write(r[13] + 4 * k, 4, r[i])
        elif op >> 12 == 12:
            n = op >> 8 & 7
            regs = [i for i in range(8) if op >> i & 1]
            address = r[n]
            if op >> 11 & 1:
                for k, i in enumerate(regs):
                    r[i] = self.read(address + 4 * k & ~3, 4)
                if n not in regs:
                    r[n] = address + 4 * len(regs)
            else:
                for k, i in enumerate(regs):
                    self.write(address + 4 * k, 4, r[i])
                r[n] = address + 4 * len(regs)
        elif op >> 12 == 13 and op >> 8 & 15 < 14:
            if self.condition(op >> 8 & 15):
                r[15] = pc + 4 + signed(op & 0xff, 8) * 2
        elif op >> 11 == 28:
            r[15] = pc + 4 + signed(op & 0x7ff, 11) * 2
        elif op >> 11 == 30:
            r[14] = pc + 4 + (signed(op & 0x7ff, 11) << 12) & MASK
        elif op >> 11 in (29, 31):
            target = r[14] + (op & 0x7ff) * 2 & MASK
            r[14] = pc + 3
            self.jump(target | 1 if op >> 11 == 31 else target & ~3)
        else:
            raise Fault(f"unknown instruction {op:04x} at {pc:#x}")
