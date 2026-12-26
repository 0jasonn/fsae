#!/usr/bin/env python3
"""Converts dsd's GNU/UAL disassembly of the hand-written GBA-era block (0x0208309c-0x0208bcd4) into mwasmarm source
and verifies it byte for byte against the ROM.

usage:
  python tools/gba_asm.py convert GAP.s GAP.o OUT.s [--start ADDR --end ADDR]
      GAP.s: dsd disassembly (build/eur/asm/_dsd_gap@main_N.s), GAP.o: dsd's delinked object for the same gap
      (build/eur/delinks/_dsd_gap@main_M.o; its relocations turn raw .byte pointer data back into .word symbols).
  python tools/gba_asm.py verify OUT.s
      assembles OUT.s with mwasmarm and compares every byte that has no relocation against the ROM; prints mismatches.

Every instruction is written with its ROM address in a trailing comment. When mwasmarm encodes an instruction
differently from the ROM (pre-UAL Thumb has several encodings for the same text), `convert` replaces it with
`.short`/`.word` of the original bytes and keeps the instruction text in the comment.
"""
import re, subprocess, sys, tempfile
from pathlib import Path
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).parent.parent
ROM = ROOT / "extract/eur/arm9/arm9.bin"
BASE = 0x02004000
MWASM = ROOT / "tools/mwccarm/dsi/1.2/mwasmarm.exe"
rom = ROM.read_bytes()

FLAG_OPS = {"movs", "adds", "subs", "lsls", "lsrs", "asrs", "ands", "orrs", "eors", "bics", "mvns", "rsbs", "muls",
            "rors", "adcs", "sbcs"}
TWO_OP = {"and", "orr", "eor", "bic", "adc", "sbc", "ror", "mul"}
CONDS = "eq|ne|cs|hs|cc|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al"


def thumb_line(mn, ops):
    """UAL Thumb -> pre-UAL Thumb (mwasmarm)."""
    args = [a.strip() for a in re.split(r",(?![^{]*\})", ops)] if ops else []
    if mn in FLAG_OPS:
        mn = mn[:-1]
    if mn == "rsb" and len(args) == 3 and args[2] in ("#0x0", "#0"):
        return "neg", f"{args[0]}, {args[1]}"
    if mn in ("lsl", "lsr", "asr") and len(args) == 3 and re.fullmatch(r"r\d+", args[2]) and args[0] == args[1]:
        args = [args[0], args[2]]
    if mn == "add" and len(args) == 3 and args[0] == args[1] and not args[2].startswith("#") and             not (re.fullmatch(r"r[0-7]", args[0]) and re.fullmatch(r"r[0-7]", args[2])):
        args = [args[0], args[2]]
    if mn in TWO_OP and len(args) == 3:
        if args[0] == args[1]:
            args = [args[0], args[2]]
        elif mn == "mul" and args[0] == args[2]:
            args = [args[0], args[1]]
    if mn in ("stm", "ldm"):
        mn += "ia"
    # dsd writes the imm3 encoding as `adds rd, rn, #imm` and the imm8 one as `adds rd, #imm`: keep the operand count.
    if mn == "mov" and len(args) == 2 and re.fullmatch(r"r[0-7]", args[0]) and re.fullmatch(r"r[0-7]", args[1]):
        return "lsl", f"{args[0]}, {args[1]}, #0"  # UAL `movs rd, rm` is LSL #0 (0x00xx); mwasmarm's mov gives ADD #0
    return mn, ", ".join(args)


def arm_line(mn, ops):
    """UAL ARM -> mwasmarm ARM (shifts as mov operands, push/pop as stmfd/ldmfd)."""
    m = re.fullmatch(rf"(push|pop)({CONDS})?", mn)
    if m:
        return ("stm" if m.group(1) == "push" else "ldm") + (m.group(2) or "") + "fd", "sp!, " + ops
    m = re.fullmatch(rf"(lsl|lsr|asr|ror)(s?)({CONDS})?", mn)
    if m:
        args = [a.strip() for a in ops.split(",")]
        if len(args) == 3:
            return "mov" + (m.group(3) or "") + m.group(2), f"{args[0]}, {args[1]}, {m.group(1)} {args[2]}"
    return mn, ops


def first_thumb(a):
    """Pre-UAL text of the 16-bit Thumb instruction at ROM address a, or None."""
    from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB
    ins = list(Cs(CS_ARCH_ARM, CS_MODE_THUMB).disasm(rom[a - BASE:a - BASE + 2], a))
    if not ins or ins[0].size != 2 or ins[0].mnemonic.startswith("b"):
        return None
    mn, ops = thumb_line(ins[0].mnemonic, ins[0].op_str)
    return f"{mn} {ops}".rstrip(), f"{ins[0].mnemonic} {ins[0].op_str}"


def gap_relocs(obj):
    e = ELFFile(open(obj, "rb"))
    syms = list(e.get_section_by_name(".symtab").iter_symbols())
    rel = e.get_section_by_name(".rela.text")
    out = {}
    for r in rel.iter_relocations():
        s = syms[r["r_info_sym"]]
        out[r["r_offset"]] = (s.name, r["r_addend"], r["r_info_type"])
    text_size = e.get_section_by_name(".text")["sh_size"]
    funcs = {s.name: (s["st_value"], s["st_size"]) for s in syms if s["st_info"]["type"] == "STT_FUNC"}
    return out, text_size, funcs


def convert(gap_s, gap_o, out_s, start=None, end=None):
    relocs, size, funcs = gap_relocs(gap_o)
    lines = Path(gap_s).read_text().splitlines()
    m = re.search(r"; 0x([0-9a-f]+)", "\n".join(lines))
    gap_base = int(m.group(1), 16)
    start = start or gap_base
    end = end or gap_base + size
    out, defined, used = [], set(), set()
    needed = set()
    for raw in lines:
        t = raw.split(";")[0]
        for h in re.findall(r"\.L_([0-9a-f]{8})", t):
            needed.add(int(h, 16))
        m2 = re.match(r"\s*b(?:l|lx|x)?(?:eq|ne|cs|hs|cc|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?\s+#0x([0-9a-f]+)", t)
        if m2:
            needed.add(int(m2.group(1), 16))

    def mark(a):
        if a in needed and a not in defined_at and start <= a < end:
            out.append(f".L_{a:08x}:")
            defined_at.add(a)
            defined.add(f".L_{a:08x}")
    defined_at = set()
    mode, addr = "thumb", gap_base
    cur_func = None
    code_label = False

    def emit(text, a=None, n=0):
        if start <= (a if a is not None else addr) < end or (a is None and start <= addr <= end):
            out.append(text)

    for raw in lines:
        line = raw.split(";")[0].rstrip()
        s = line.strip()
        if not s or s.startswith((".syntax", ".include", ".text")):
            continue
        m = re.fullmatch(r"(thumb|arm)_func_start (\S+)", s)
        if m:
            mode, cur_func = m.group(1), m.group(2)
            addr = gap_base + funcs[cur_func][0]
            if start <= addr < end:
                glob = out.pop() if out and out[-1].strip() == f".global {cur_func}" else None
                out.append("")
                out.append(f"    .{mode}")
                if glob:
                    out.append(f"    .global {cur_func}")  # after the mode directive: mwasmarm takes the mode from here
                out.append(f"    .type {cur_func}, @function")
                mark(addr)
            continue
        m = re.fullmatch(r"(thumb|arm)_func_end (\S+)", s)
        if m:
            if start <= gap_base + funcs[m.group(2)][0] < end:
                out.append(f"    .size {m.group(2)}, . - {m.group(2)}")
            continue
        if s.startswith(".global"):
            name = s.split()[1]
            a = gap_base + funcs[name][0] if name in funcs else addr
            if start <= a < end:
                out.append(s)
            continue
        m = re.match(r"([A-Za-z_.$][\w.$@]*):\s*(.*)", s)
        if m:
            lab, rest = m.group(1), m.group(2)
            if lab.startswith(".L_"):
                la = int(lab[3:], 16)
                if la != addr:
                    raise SystemExit(f"address drift at {lab}: tracked {addr:#x}")
            if start <= addr < end and not (lab.startswith(".L_") and addr in defined_at):
                if not lab.startswith(".L_") and f".global {lab}" not in out[-4:] and f"    .global {lab}" not in out[-4:]:
                    out.append(f"    .global {lab}")  # named entry points (mid-function labels too) are called from C
                if not lab.startswith(".L_") and f"    .type {lab}, @function" not in out[-6:]:
                    out.append(f"    .type {lab}, @function")  # so the linker turns ARM callers' bl into blx
                out.append(f"{lab}:")
                defined.add(lab)
                code_label = not lab.startswith(".L_") and mode == "thumb"
                if lab.startswith(".L_"):
                    defined_at.add(addr)
            s = rest
            if not s:
                continue
        if code_label and (s.startswith(".word") or s.startswith(".byte")) and first_thumb(addr):
            # A named entry point dsd left undecoded: emit its first instruction as code so the object gets a $t
            # mapping symbol there (ARM callers' bl then become blx); the remaining bytes follow as data.
            txt, ual = first_thumb(addr)
            if start <= addr < end:
                out.append(f"    {txt} ; {addr:08x} {ual}")
            raw_bytes = rom[addr - BASE + 2:addr - BASE + (4 if s.startswith(".word") else len(s.split(None, 1)[1].split(",")))]
            addr += 2
            s = ".byte " + ", ".join(f"{b:#04x}" for b in raw_bytes) if raw_bytes else ""
            code_label = False
            if not s:
                continue
        code_label = False if not s.startswith((".word", ".byte")) else code_label
        if s.startswith(".word"):
            mark(addr)
            val = s.split(None, 1)[1]
            off = addr - gap_base
            if off in relocs and not re.fullmatch(r"\w+(\+\d+)?", val):
                n, add, _ = relocs[off]
                val = n + (f"+{add}" if add else "")
            if not val.startswith("0x") and not val.isdigit():
                used.add(re.split(r"[+-]", val)[0])
            if start <= addr < end:
                out.append(f"    .word {val} ; {addr:08x}")
            addr += 4
            continue
        if s.startswith(".byte"):
            bs = [int(x, 16) for x in s.split(None, 1)[1].split(",")]
            i = 0
            while i < len(bs):
                mark(addr)
                off = addr - gap_base
                if off in relocs and relocs[off][2] == 2 and i + 4 <= len(bs):
                    n, add, _ = relocs[off]
                    used.add(n)
                    if start <= addr < end:
                        out.append(f"    .word {n}{'+' + str(add) if add else ''} ; {addr:08x}")
                    i += 4; addr += 4
                    continue
                if addr % 4 == 0 and i + 4 <= len(bs) and not any((addr - gap_base + k) in relocs or (addr + k) in needed for k in range(1, 4)):
                    w = int.from_bytes(bytes(bs[i:i + 4]), "little")
                    if start <= addr < end:
                        out.append(f"    .word {w:#010x} ; {addr:08x}")
                    i += 4; addr += 4
                    continue
                if start <= addr < end:
                    out.append(f"    .byte {bs[i]:#04x} ; {addr:08x}")
                i += 1; addr += 1
            continue
        mark(addr)
        mn, _, ops = s.partition(" ")
        ops = ops.strip()
        ops = re.sub(r"^#0x([0-9a-f]+)$", lambda q: f".L_{int(q.group(1), 16):08x}", ops) if re.match(r"b", mn) else ops
        if mode == "thumb":
            mn2, ops2 = thumb_line(mn, ops)
            hw = int.from_bytes(rom[addr - BASE:addr - BASE + 2], "little")
            a3 = [x.strip() for x in ops2.split(",")]
            if mn2 in ("add", "sub") and len(a3) == 3 and a3[2].startswith("#") and hw >> 11 in (0b00110, 0b00111):
                ops2 = f"{a3[0]}, {a3[2]}"  # imm8 encoding (add/sub rd, #imm8)
            n = 4 if mn in ("bl", "blx") else 2
        else:
            mn2, ops2 = arm_line(mn, ops)
            n = 4
        for tok in re.findall(r"(?<![#\w.])([A-Za-z_][\w$@]*)", ops2):
            if not re.fullmatch(r"r\d+|sp|lr|pc|ip|fp|sl|sb|lsl|lsr|asr|ror|rrx", tok):
                used.add(tok)
        if start <= addr < end:
            out.append(f"    {mn2} {ops2}".rstrip() + f" ; {addr:08x} {s}")
        addr += n
    externs = sorted(used - defined - {l.split()[1] for l in out if l.strip().startswith(".global")})
    header = ["; Hand-written GBA-era code (Thumb, a few ARM routines), assembled with mwasmarm.",
              f"; {start:#010x}-{end:#010x}. Generated by tools/gba_asm.py from dsd's disassembly; instructions that",
              "; mwasmarm encodes differently from the ROM are kept as .short/.word with the instruction in the comment.",
              "", "    .text"] + [f"    .extern {e}" for e in externs]
    Path(out_s).write_text("\n".join(header + out) + "\n", newline="\n")


def assemble(src, obj):
    r = subprocess.run([str(MWASM), "-proc", "arm5TE", "-c", str(src), "-o", str(obj)], capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stdout + r.stderr)


def compare(src):
    """Returns ({address: (expected bytes, got bytes)}, start address)."""
    text = Path(src).read_text()
    addrs = [int(a, 16) for a in re.findall(r"; ([0-9a-f]{8})", text)]
    start = min(addrs)
    with tempfile.TemporaryDirectory() as td:
        obj = Path(td) / "t.o"
        assemble(src, obj)
        import io
        e = ELFFile(io.BytesIO(obj.read_bytes()))
        data = e.get_section_by_name(".text").data()
        rel = e.get_section_by_name(".rela.text")
        masked = set()
        for r in (rel.iter_relocations() if rel else []):
            n = 4
            masked |= set(range(r["r_offset"], r["r_offset"] + n))
    exp = rom[start - BASE:start - BASE + len(data)]
    bad = {}
    for i in range(0, len(data), 2):
        if i in masked:
            continue
        if data[i:i + 2] != exp[i:i + 2]:
            bad[start + i] = (exp[i:i + 2], data[i:i + 2])
    return bad, start, len(data)


def to_raw(lines, idx):
    """Replaces the instruction on line idx by its ROM bytes (.short in Thumb code, .word in ARM code)."""
    l = lines[idx]
    m = re.search(r"; ([0-9a-f]{8}) (.*)$", l)
    if not m or l.strip().startswith((".word", ".byte", ".short")):
        return False
    a = int(m.group(1), 16)
    mode = "thumb"
    for j in range(idx, -1, -1):
        if lines[j].strip() in (".thumb", ".arm"):
            mode = lines[j].strip()[1:]
            break
    mn = l.split()[0]
    if mode == "arm":
        raw = f"    .word {int.from_bytes(rom[a - BASE:a - BASE + 4], 'little'):#010x}"
    elif mn in ("bl", "blx"):
        return False
    else:
        raw = f"    .short {int.from_bytes(rom[a - BASE:a - BASE + 2], 'little'):#06x}"
    lines[idx] = f"{raw} ; {m.group(1)} {m.group(2)} (raw: mwasmarm encodes it differently)"
    return True


def fix(src):
    """Replaces instructions that mwasmarm rejects or mis-encodes with raw ROM bytes until the object matches."""
    for _ in range(60):
        lines = Path(src).read_text().splitlines()
        tmp_o = Path(tempfile.gettempdir()) / "gba_asm_fix.o"
        r = subprocess.run([str(MWASM), "-proc", "arm5TE", "-c", str(src), "-o", str(tmp_o)], capture_output=True, text=True)
        errs = []
        txt = (r.stdout + r.stderr).splitlines()
        for i, t in enumerate(txt):
            if t.startswith("#   Error:"):
                m = re.match(r"#\s+(\d+):", txt[i - 1])
                if m:
                    errs.append(int(m.group(1)) - 1)
        if errs:
            print(f"  {len(errs)} assembler errors -> raw", file=sys.stderr)
            changed = [to_raw(lines, e) for e in errs]
            Path(src).write_text(chr(10).join(lines) + chr(10), newline="\n")
            if not any(changed):
                raise SystemExit("unfixable assembler errors on lines " + str([e + 1 for e in errs][:10]))
            continue
        bad, start, n = compare(src)
        if not bad:
            return 0
        addr_line = {}
        for i, l in enumerate(lines):
            m = re.search(r"; ([0-9a-f]{8}) ", l)
            if m:
                addr_line[int(m.group(1), 16)] = i
        changed = False
        for a in bad:
            for cand in (a, a - 2):
                if cand in addr_line:
                    changed |= to_raw(lines, addr_line[cand])
                    break
        Path(src).write_text(chr(10).join(lines) + chr(10), newline="\n")
        if not changed:
            break
    bad, _, _ = compare(src)
    return len(bad)


if __name__ == "__main__":
    cmd = sys.argv[1]
    if cmd == "convert":
        a = sys.argv[2:]
        start = int(a[a.index("--start") + 1], 16) if "--start" in a else None
        end = int(a[a.index("--end") + 1], 16) if "--end" in a else None
        convert(a[0], a[1], a[2], start, end)
        left = fix(a[2])
        print(f"{a[2]}: {left} mismatching halfwords left")
    elif cmd == "verify":
        bad, start, n = compare(sys.argv[2])
        for k in sorted(bad)[:40]:
            print(f"{k:08x}: rom {bad[k][0].hex()} got {bad[k][1].hex()}")
        print(f"{len(bad)} mismatching halfwords in {n:#x} bytes from {start:#x}")
