"""Regenerates src/gba/*.s: splits the GBA-era Thumb block into named .s units (src/gba/*.s) with tools/gba_asm.py.
Local labels that another unit reaches with `bl` become global `gba_L_<addr>` symbols.
Inputs (saved copies, dsd regenerates its own once the units exist): scratch/gba/gap.s (dsd dis of the block) and
scratch/gba/gap.o (dsd's delinked object of the same gap, for its relocations). To recreate them, remove the src/gba
units from config/eur/arm9/delinks.txt, run `tools/dsd.exe delink` and `tools/dsd.exe dis` (see build.ninja), copy the
gap files that start at 0x0208309c, and restore delinks.txt.
The saved copies keep the names of the day they were made; the units get today's names from symbols.txt, by
address. Comments above a `.global` line are kept.
usage: python tools/gba_split.py"""
import re, sys
from pathlib import Path
sys.path.insert(0, 'tools')
import gba_asm
from capstone import Cs, CS_ARCH_ARM, CS_MODE_THUMB
gba_asm_thumb = Cs(CS_ARCH_ARM, CS_MODE_THUMB)

GAP_S = 'scratch/gba/gap.s'
GAP_O = 'scratch/gba/gap.o'
UNITS = [
    ('gba_screen', 0x0208309c, 0x02083b1c, 'Screen and fade helpers (called from zelda_fade, ending, staff roll, multiplay main).'),
    ('gba_cell', 0x02083b1c, 0x02084374, 'Map cell lookups and checks (GetCellKind, areacheck/motiagecheck/fumi helpers).'),
    ('gba_objwork', 0x02084374, 0x020846c4, 'ARM object-work routines and Random.'),
    ('gba_enemy', 0x020846c4, 0x020856c0, 'Enemy helpers (GenericKnockback, EnemyFunctionHandler, FindTargetInRange, movement).'),
    ('gba_object', 0x020856c0, 0x020867d8, 'Shared object physics/collision helpers used by most stage objects.'),
    ('gba_core', 0x020867d8, 0x0208919c, 'Internal engine routines reached only from other GBA-era code.'),
    ('gba_actor', 0x0208919c, 0x0208a054, 'Player, arrow, beam and throw helpers.'),
    ('gba_misc', 0x0208a054, 0x0208bcd4, 'Remaining GBA-era routines (set53 rows, player and stop-block helpers).'),
]
CURRENT = {}  # address -> name in symbols.txt
THUMB_LABELS = {}  # the same for kind:label(thumb), without local labels
for l in Path('config/eur/arm9/symbols.txt').read_text(encoding='utf-8').splitlines():
    m = re.match(r'(\S+) kind:\S+ addr:0x([0-9a-f]+)', l)
    if m:
        CURRENT.setdefault(int(m.group(2), 16), m.group(1))
        if ' kind:label(thumb) ' in l and not l.startswith('.L_'):
            THUMB_LABELS.setdefault(int(m.group(2), 16), m.group(1))
ARM_ROUTINES = [(CURRENT[a], a) for a in (0x020836b8, 0x02084374, 0x02084460)]
NL = chr(10)


def current_names(text):
    """Replaces the func_/data_ placeholders of the saved disassembly by the names symbols.txt has now."""
    def name(m):
        return CURRENT.get(int(m.group(1), 16), m.group(0))
    return re.sub(r'\b(?:_Z13)?(?:func|data)_([0-9a-f]{8})(?![0-9a-f])\w*', name, text)


gba_asm.convert(GAP_S, GAP_O, 'scratch/gba/whole.s')
refs = []
for l in Path('scratch/gba/whole.s').read_text().splitlines():
    m = re.search(r'; ([0-9a-f]{8})', l)
    if m:
        for t in re.findall(r'\.L_([0-9a-f]{8})', l.split(';')[0]):
            refs.append((int(m.group(1), 16), int(t, 16)))
unit_of = lambda a: next(n for n, s, e, _ in UNITS if s <= a < e)
cross = {t for a, t in refs if unit_of(a) != unit_of(t)}
print(len(cross), 'labels reached across units')


def read_comments(path):
    """Comment lines that stand above a `.global NAME` line, by name; they are put back into the regenerated file."""
    found, block = {}, []
    for line in path.read_text(encoding='utf-8').splitlines() if path.exists() else []:
        m = re.match(r'    \.global (\S+)', line)
        if m and block:
            found[m.group(1)] = block
        block = block + [line] if line.startswith('; ') else []
    return found


def decode_run(lines, i, names):
    """Turns the .word/.byte lines from line i on (code that dsd took for data) into instructions, so that the assembler
    marks the label above them as Thumb. Stops at the first other line; branches need a label in the file, else they stay raw."""
    raw = re.compile(r'    \.(?:word|byte) 0x[0-9a-f]+ ; ([0-9a-f]{8})$')
    j = i
    while raw.match(lines[j]) or re.match(r'\.L_\w+:$', lines[j]):
        j += 1
    local = {int(l[3:-1], 16): l for l in lines[i:j] if l.startswith('.L_')}
    addrs = [int(m.group(1), 16) for m in map(raw.match, lines[i:j]) if m]
    if not addrs:
        return
    a = addrs[0]
    end = addrs[-1] + (4 if '.word' in lines[j - 1] else 1)
    code = list(gba_asm_thumb.disasm(gba_asm.rom[a - gba_asm.BASE:end - gba_asm.BASE], a))
    starts = {ins.address for ins in code}
    for ins in code:
        m = re.fullmatch(r'#0x([0-9a-f]+)', ins.op_str)
        if m and ins.mnemonic not in ('bl', 'blx') and int(m.group(1), 16) in starts:
            local.setdefault(int(m.group(1), 16), f'.L_{int(m.group(1), 16):08x}:')
    out = []
    while a < end:
        if a in local:
            out.append(local[a])
        ins = next(gba_asm_thumb.disasm(gba_asm.rom[a - gba_asm.BASE:end - gba_asm.BASE], a))
        text = f'{ins.mnemonic} {ins.op_str}'.rstrip()
        m = re.fullmatch(r'#0x([0-9a-f]+)', ins.op_str)
        if m:
            target = int(m.group(1), 16)
            label = names.get(target) if ins.mnemonic in ('bl', 'blx') else f'.L_{target:08x}'
            if ins.mnemonic in ('bl', 'blx') and label:
                code = f'{ins.mnemonic} {label}'
            elif label and (f'{label}:' in lines or target in local):
                code = f'{ins.mnemonic} {label}'
            else:
                code = ' '.join(f'{x:#04x},' for x in ins.bytes).rstrip(',')
                code = '.byte ' + code
        else:
            code = ' '.join(gba_asm.thumb_line(ins.mnemonic, ins.op_str)).rstrip()
        out.append(f'    {code} ; {a:08x} {text}')
        a += ins.size
    lines[i:j] = out


def add_labels(lines, start, end):
    """Adds the thumb labels of symbols.txt that the saved disassembly does not have: entries of the player tables that
    lie inside a longer routine. The label goes above the line of its address (and above a local label there)."""
    have = {l[:-1] for l in lines if re.match(r'[A-Za-z_]\w*:$', l)}
    for addr, name in sorted(THUMB_LABELS.items()):
        if not start <= addr < end or name in have:
            continue
        i = next(k for k, l in enumerate(lines) if re.search(rf'; {addr:08x}\b', l) and not l.startswith(';'))
        while re.match(r'\.L_\w+:$|gba_L_\w+:$', lines[i - 1]):
            i -= 1
        lines[i:i] = [f'    .global {name}', f'    .type {name}, @function', f'{name}:']
        decode_run(lines, i + 3, CURRENT)
    calls = {m.group(1) for m in (re.match(r'    blx? ([A-Za-z_]\w*) ;', l) for l in lines) if m}
    known = {l.split()[1] for l in lines if l.startswith(('    .extern ', '    .global '))}
    last = max(k for k, l in enumerate(lines) if l.startswith('    .extern '))
    lines[last + 1:last + 1] = [f'    .extern {n}' for n in sorted(calls - known)]
    return lines


for name, s, e, desc in UNITS:
    out = Path(f'src/gba/{name}.s')
    comments = read_comments(out)
    gba_asm.convert(GAP_S, GAP_O, out, s, e)
    text = current_names(out.read_text())
    for t in cross:
        text = text.replace(f'.L_{t:08x}', f'gba_L_{t:08x}')
    # mwasmarm marks an ARM routine Thumb when a literal earlier in the same file refers to it (the linker then sets
    # bit 0); those literals are written as the plain address.
    for arm_name, arm_addr in ARM_ROUTINES:
        if NL + arm_name + ':' in text:
            pat = r'    \.word ' + arm_name + r' ; ([0-9a-f]{8})'
            text = re.sub(pat, lambda m, n=arm_name, a=arm_addr:
                          f'    .word {a:#010x} ; {m.group(1)} {n} (ARM routine, plain address)', text)
    lines = text.splitlines()
    defined = {t for t in cross if f'gba_L_{t:08x}:' in text}
    used = {t for t in cross if f'gba_L_{t:08x}' in text} - defined
    i = lines.index('    .text') + 1
    lines[i:i] = [f'    .extern gba_L_{t:08x}' for t in sorted(used)] + [f'    .global gba_L_{t:08x}' for t in sorted(defined)]
    lines[0] = f'; {desc}'
    lines.insert(1, '; Hand-written GBA-era code (Thumb, a few ARM routines), assembled with mwasmarm.')
    add_labels(lines, s, e)
    for label, block in comments.items():
        if f'    .global {label}' in lines:
            i = lines.index(f'    .global {label}')
            lines[i:i] = block
    out.write_text(NL.join(lines) + NL, newline=NL)
    gba_asm.fix(out)
    text = out.read_text()
    # Names that were real ones when the copies were saved, but have changed since, cannot be mapped by address.
    known = set(CURRENT.values())
    stale = [n for n in re.findall(r'^    \.(?:extern|global) (\S+)', text, re.M) if n not in known and not n.startswith('gba_L_')]
    if stale:
        print('NOT IN symbols.txt (recreate the saved copies):', ', '.join(stale))
    bad, st, n = gba_asm.compare(out)
    print(name, hex(s), hex(e), 'size', hex(n), 'mismatches', len(bad), 'raw', text.count('(raw:'))
