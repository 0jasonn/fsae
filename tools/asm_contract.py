#!/usr/bin/env python3
"""What the callers of the assembly in src/gba expect from its routines: asm_contract.py UNIT [NAME [REGISTER]]
(UNIT: gba_cell, gba_object, ...; the gba_ may be left out)

For each routine of src/gba/gba_UNIT.s:
  in    registers whose value it reads (arguments)
  keep  registers it never changes and that an assembly caller still uses after the call
  out   registers it changes and that an assembly caller uses after the call (results); n, z, c and v are the condition flags
and who calls it. A C++ routine only keeps r4 to r11 and only returns r0, so anything else needs an entry in
src/gba/portable/gba_bridge.s. The result comes from a data flow analysis of the code in the normal build. It can name a register
too many (a value that is only pushed and popped counts as used), but should not miss one. With REGISTER it shows for every caller the way to
the first instruction that uses it, to judge that."""
import re
import sys
from collections import defaultdict
from pathlib import Path

import capstone
from capstone.arm import ARM_CC_AL, ARM_CC_INVALID

sys.path.insert(0, str(Path(__file__).parent))
from portable_case import Image  # noqa: E402

BUILD = Path("build/eur")
START, END = 0x0208309c, 0x0208bcd4
LOW = {f"r{i}" for i in range(4)}
FLAGS = {"n", "z", "c", "v"}
REGS = [f"r{i}" for i in range(13)] + ["n", "z", "c", "v"]
ALIAS = {"sb": "r9", "sl": "r10", "fp": "r11", "ip": "r12"}
PARAMETERS = re.compile(r"^_Z(\d+)")
TESTED = {"eq": "z", "ne": "z", "hs": "c", "lo": "c", "mi": "n", "pl": "n", "vs": "v", "vc": "v", "hi": "cz", "ls": "cz", "ge": "nv", "lt": "nv",
          "gt": "nzv", "le": "nzv"}
DECLARED = {}  # unmangled name -> number of parameters, from the headers


def parameter_count(name):
    """Number of register arguments of a mangled name; 4 when unknown."""
    m = PARAMETERS.match(name)
    if not m:
        if not DECLARED:
            for header in Path("include").rglob("*.h"):
                for name_, text in re.findall(r"\b(\w+)\(([^()]*)\);", header.read_text(encoding="utf-8")):
                    DECLARED[name_] = 0 if text.strip() in ("", "void") else min(4, text.count(",") + 1)
        return DECLARED.get(name, 4)
    rest = name[m.end() + int(m[1]):]
    if rest == "v":
        return 0
    return min(4, len(re.findall(r"P+K?(?:\d+OBJ_WORK_|S\w?_|\w)|S\d?_|[a-z]", re.sub(r"P(K?)9OBJ_WORK_", r"Ph", rest))))


class Analysis:
    def __init__(self):
        self.image = Image(BUILD)
        self.names = defaultdict(list)
        for name, value in self.image.symbols.items():
            if not name.startswith(("$", ".L_")):
                self.names[value & ~1].append(name)
        self.nodes = {}     # address -> (uses, defs, successors, calls, kind)
        self.calls = defaultdict(list)   # entry -> [address of the call]
        self.pointers = set()            # entries whose address stands in data
        self.external = set()            # entries called from other code
        self.decoders = {t: capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB if t else capstone.CS_MODE_ARM) for t in (0, 1)}
        for d in self.decoders.values():
            d.detail = True
        self.find_outside_references()
        modes = {a: m == "$t" for a, m in self.image.modes.items()}
        todo = [(a, modes.get(a, True)) for a in self.names if START <= a < END and self.is_code(a)]
        todo += [(a & ~1, True) for a in self.pointers]
        while todo:
            address, thumb = todo.pop()
            if address in self.nodes or not START <= address < END:
                continue
            todo += self.decode(address, thumb)
        self.solve()

    def is_code(self, address):
        mode = max((a for a in self.image.modes if a <= address), default=None)
        return self.image.modes.get(mode) != "$d"

    def find_outside_references(self):
        """Pointers in all data, and branches from the code outside."""
        for at in range(0x02004000, 0x02130000, 4):
            word = self.image.read(at, 4)
            if START <= word < END and word & 1:
                self.pointers.add(word & ~1)
            if not START <= at < END:
                top = word >> 24
                if top == 0xfa or top == 0xfb:  # blx from ARM code
                    offset = (word & 0xffffff) - (0x1000000 if word & 0x800000 else 0)
                    target = at + 8 + offset * 4 + (top & 1) * 2
                elif top & 15 == 11 and top >> 4 < 15:
                    offset = (word & 0xffffff) - (0x1000000 if word & 0x800000 else 0)
                    target = at + 8 + offset * 4
                else:
                    continue
                if START <= target < END:
                    self.external.add(target)

    def decode(self, address, thumb):
        code = bytes(self.image.read(address + i, 1) for i in range(4))
        instruction = next(self.decoders[thumb].disasm(code, address, 1), None)
        if instruction is None:
            self.nodes[address] = (set(), set(), [], None, "bad")
            return []
        name = instruction.mnemonic
        read, written = instruction.regs_access()
        clean = lambda regs: {ALIAS.get(instruction.reg_name(r), instruction.reg_name(r)) for r in regs} & set(REGS)
        uses, defs = clean(read), clean(written)
        conditional = instruction.cc not in (ARM_CC_AL, ARM_CC_INVALID)
        operation = name.removesuffix(".w")
        if instruction.update_flags or operation in ("cmp", "cmn", "tst", "teq"):
            defs |= {"n", "z"}
            if re.match(r"(lsl|lsr|asr|ror|add|sub|rsb|neg|cmp|cmn|adc|sbc|rsc)", operation):
                defs.add("c")
            if re.match(r"(add|sub|rsb|neg|cmp|cmn|adc|sbc|rsc)", operation):
                defs.add("v")
        if conditional:
            uses |= set(next((f for c, f in TESTED.items() if operation.endswith(c)), "nzcv"))
        if re.match(r"(adc|sbc|rsc)", operation):
            uses.add("c")
        if name in ("push", "pop") or "sp!" in instruction.op_str:  # saving and restoring is neither a use nor a change
            uses -= {f"r{i}" for i in range(4, 12)}
            defs -= {f"r{i}" for i in range(4, 12)}
        if name.startswith("eor") and len(set(instruction.op_str.replace(" ", "").split(","))) == 1:
            uses = set()
        after = address + instruction.size
        target = instruction.operands[0].imm if instruction.operands and instruction.operands[0].type == 2 else None
        todo = []
        if name in ("bl", "blx") and target is not None:
            self.nodes[address] = (uses, defs, [after], target, "call")
            self.calls[target].append(address)
            return [(after, thumb), (target, thumb if name == "bl" else not thumb)]
        if name == "blx":
            self.nodes[address] = (uses | LOW, set(), [after], None, "indirect")
            return [(after, thumb)]
        if name == "bx" and instruction.op_str != "lr":
            follow = self.return_address(address, thumb)
            self.nodes[address] = (uses | LOW, set(), [follow] if follow else [], None, "indirect" if follow else "return")
            return [(follow, True)] if follow else []
        if re.match(r"b(eq|ne|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le)?(\.w|\.n)?$", name):
            follow = [target] + ([after] if conditional else [])
            self.nodes[address] = (uses, defs, follow, None, "")
            return [(a, thumb) for a in follow]
        ends = name.startswith("bx") or "pc" in instruction.op_str and (name.startswith("pop") or name.startswith("ldm")) \
            or name.startswith("mov") and instruction.op_str.startswith("pc") or name.startswith("ldr") and instruction.op_str.startswith("pc")
        self.nodes[address] = (uses, defs, [after] if not ends or conditional else [], None, "return" if ends else "")
        if not ends or conditional:
            todo.append((after, thumb))
        return todo

    def return_address(self, address, thumb):
        """'ldr rX, =label; mov lr, rX; bx rY' is a call that comes back at label."""
        source = None
        for at in range(address - 2, address - 16, -2):
            code = bytes(self.image.read(at + i, 1) for i in range(2))
            instruction = next(self.decoders[1].disasm(code, at, 1), None) if thumb else None
            if instruction is None:
                continue
            if instruction.mnemonic == "mov" and instruction.op_str.startswith("lr, "):
                source = instruction.op_str[4:]
                if source == "pc":
                    return at + 4
            elif source and instruction.mnemonic == "ldr" and instruction.op_str.startswith(source + ", [pc"):
                word = self.image.read((at + 4 & ~3) + instruction.operands[1].mem.disp, 4)
                return word & ~1 if START <= word < END else None
        return None

    def solve(self):
        # Entries that can reach each return
        entries = set(a for a in self.calls if a in self.nodes) | {a for a in self.names if a in self.nodes} | (self.pointers & set(self.nodes))
        self.entries = entries
        self.body = {}
        for entry in entries:
            seen, todo = set(), [entry]
            while todo:
                a = todo.pop()
                if a in seen or a not in self.nodes:
                    continue
                seen.add(a)
                todo += self.nodes[a][2]
            self.body[entry] = seen
        returns = defaultdict(set)
        for entry, body in self.body.items():
            for a in body:
                if self.nodes[a][4] == "return":
                    returns[a].add(entry)
        # Registers a routine may change, and changes on every path
        self.may = {e: set() for e in entries}
        outside = LOW | {"r12"} | FLAGS
        changed = True
        while changed:
            changed = False
            for e in entries:
                new = set()
                for a in self.body[e]:
                    _, defs, _, target, kind = self.nodes[a]
                    new |= defs
                    if kind == "call":
                        new |= self.may.get(target, outside)
                    elif kind == "indirect":
                        new |= outside
                if new != self.may[e]:
                    self.may[e] = new
                    changed = True
        full = set(REGS)
        must = {a: set(full) for a in self.nodes}
        changed = True
        while changed:
            changed = False
            for a, (_, defs, follow, target, kind) in self.nodes.items():
                own = set(defs)
                if kind == "call":
                    own |= must.get(target, outside) if target in self.nodes else outside
                rest = set(full) if follow else set()
                for f in follow:
                    rest &= must.get(f, full)
                new = own | rest
                if kind == "bad":
                    new = set(full)
                if new != must[a]:
                    must[a] = new
                    changed = True
        self.must = must
        # Arguments: liveness that ends at the returns
        self.solve_liveness(entries, returns, must, outside, False)
        self.arguments = {e: self.before[e] for e in entries}
        self.solve_liveness(entries, returns, must, outside, True)

    def solve_liveness(self, entries, returns, must, outside, callers):
        self.before = {a: set() for a in self.nodes}
        self.after = {a: set() for a in self.nodes}
        indirect_calls = [a for a, n in self.nodes.items() if n[4] == "indirect"]
        order = sorted(self.nodes, reverse=True)
        changed = True
        while changed:
            changed = False
            for a in order:
                uses, defs, follow, target, kind = self.nodes[a]
                live = set()
                for f in follow:
                    live |= self.before.get(f, set())
                if kind == "return" and callers:
                    for e in returns[a]:
                        for site in self.calls.get(e, ()):
                            live |= self.after.get(site, set())
                        if e in self.pointers:
                            for site in indirect_calls:
                                live |= self.after[site]
                if kind == "call":
                    if target in self.nodes:
                        before = self.before[target] | (live - must[target])
                    else:
                        names = self.names.get(target & ~1, [""])
                        before = {f"r{i}" for i in range(parameter_count(names[0]))} | (live - outside)
                    before |= uses - LOW
                else:
                    before = uses | (live - defs)
                if live != self.after[a] or before != self.before[a]:
                    self.after[a], self.before[a] = live, before
                    changed = True

    def contract(self, name):
        """Registers and flags that assembly callers use after calling a routine."""
        entry, live = self.image.symbols[name] & ~1, set()
        sites = list(self.calls.get(entry, ()))
        if entry in self.pointers:
            sites += [a for a, n in self.nodes.items() if n[4] == "indirect"]
        for site in sites:
            live |= self.after.get(site, set())
        return sorted(live - {f"r{i}" for i in range(4, 12)}, key=REGS.index)

    def why(self, site, register):
        """The way from a call to the first use of a register."""
        todo, seen = [(self.nodes[site][2][0], [site])], set()
        while todo:
            a, way = todo.pop(0)
            if a in seen or a not in self.nodes or register not in self.before[a]:
                continue
            seen.add(a)
            uses, defs, follow, target, kind = self.nodes[a]
            if register in uses or kind == "call" and target not in self.nodes:
                return way + [a]
            if kind == "call":
                if register in self.arguments.get(target, ()):
                    todo.append((target, way + [a]))
                    continue
            if kind == "return":
                for entry in self.entries:
                    if a in self.body[entry]:
                        todo += [(self.nodes[c][2][0], way + [a, c]) for c in self.calls.get(entry, ()) if c in self.nodes]
            todo += [(f, way) for f in follow]
        return None

    def text(self, address):
        mode = max((m for m in self.image.modes if m <= address), default=None)
        code = bytes(self.image.read(address + i, 1) for i in range(4))
        instruction = next(self.decoders[self.image.modes.get(mode) == "$t"].disasm(code, address, 1), None)
        text = f"{instruction.mnemonic} {instruction.op_str}" if instruction else "?"
        m = re.search(r"#0x([0-9a-f]{7})$", text)
        name = self.names.get(int(m[1], 16) & ~1) if m else None
        return f"{address:08x} {text}" + (f" ({name[0]})" if name else "")

    def owner(self, address):
        """Name of the routine that holds an address."""
        at = max((a for a in self.entries if a <= address and a in self.names), default=None)
        return self.names[at][0] if at is not None else hex(address)


def main():
    lines = Path("config/eur/arm9/delinks.txt").read_text()
    m = re.search(rf"(?m)^src/gba/gba_{sys.argv[1].removeprefix("gba_").removesuffix(".s")}\.s:\n(?:    .*\n)*?    \.text\s+start:(0x\w+) end:(0x\w+)", lines)
    low, high = int(m[1], 16), int(m[2], 16)
    analysis = Analysis()
    key = lambda r: REGS.index(r)
    for entry in sorted(analysis.entries):
        names = analysis.names.get(entry) or [f"(no label) {entry:08x}"]
        if not low <= entry < high or len(sys.argv) > 2 and sys.argv[2] not in names:
            continue
        sites = [s for s in analysis.calls.get(entry, ()) if s in analysis.nodes]
        inside = [s for s in sites if low <= s < high]
        far = [s for s in sites if not low <= s < high]
        live = defaultdict(list)
        for s in far:
            for r in analysis.after[s] - {f"r{i}" for i in range(4, 12)}:
                live[r].append(s)
        show = lambda regs: " ".join(sorted(regs, key=key)) or "-"
        keep, out = {r for r in live if r not in analysis.may[entry]}, {r for r in live if r in analysis.may[entry]}
        reads = analysis.arguments[entry]
        print(f"{' / '.join(names)}  {entry:08x}\n    in {show(reads)} | keep {show(keep)} | out {show(out)}")
        flags = [f"{len(inside)} calls in this file"] * bool(inside) + ["C++ or ARM code"] * (entry in analysis.external) + ["a pointer"] * (entry in analysis.pointers)
        if far:
            flags.append("other files: " + ", ".join(f"{analysis.owner(s)} {s:08x} ({show(analysis.after[s] - {f'r{i}' for i in range(4, 12)})})" for s in far))
        print(f"    used by {'; '.join(flags) or 'nobody found'}")
        if len(sys.argv) > 3:
            for s in far:
                if sys.argv[3] in analysis.after[s]:
                    way = analysis.why(s, sys.argv[3])
                    print(f"    {analysis.owner(s)} {s:08x}: " + (" -> ".join(analysis.text(a) for a in way) if way else
                                                          "only after the return of a routine from a table, hardly a real use"))


if __name__ == "__main__":
    main()
