"""Random cases for gba_actor: items, reach, actions, floors and boots of the players."""
import re
import zlib
from pathlib import Path

FREE = 0x02300000
BOXES = FREE + 0x100
WORK = 0x94  # size of PlayerData
SLOT = 0x1c  # size of PlayerItemSlot
MASKS = {1: 0xff, 2: 0xffff, 4: 0xffffffff}
STRAIGHT = (0, 8, 0x10, 0x18)
ROM = Path("extract/eur/arm9/arm9.bin").read_bytes()
ACTOR = Path("src/gba/gba_actor.s").read_text()
ANIMATE, INIT_ANIMATION = "_Z22UpdateAnimationLoadGfxP9OBJ_WORK_h", "_Z20InitAnimationLoadGfxP9OBJ_WORK_hh"
MAIN = "_Z6PlMainP9OBJ_WORK_"


def rom(address, size):
    return int.from_bytes(ROM[address - 0x02004000:address - 0x02004000 + size], "little")


def pairs(address):
    """Keys and values of a list for SearchPairList."""
    out = []
    while rom(address, 2):
        out.append((rom(address, 2), rom(address + 2, 2)))
        address += 4
    return out


def signed(value, bits):
    value &= (1 << bits) - 1
    return value - (1 << bits) if value >> (bits - 1) else value


def junk(cpu, keep, flags=True):
    """What a call leaves in the registers: nothing to rely on, but the assembly of the players keeps r0 (keep)."""
    if not keep or cpu.portable and not cpu.hooked.endswith("_asm"):
        cpu.r[0] = 0x0badbad0
    cpu.r[1:4] = [0x0badbad1, 0x0badbad2, 0x0badbad3]
    cpu.r[12] = 0x0badbadc


class World:
    """Four players, entity(0) to entity(3), with their work and item slots, and other objects behind them. self.me is the one under test."""

    def __init__(self, case):
        self.case, self.rng = case, case.rng
        rng = case.rng
        self.me = rng.randrange(4)
        self.near = (0x200, 0x200)
        self.slots = [rom(case.symbols["playerItemSlots"] + 4 * i, 4) for i in range(4)]
        self.works = [case.symbols["playerWork"] + WORK * i for i in range(4)]
        self.entities = [case.entity(i) for i in range(10)]
        for i in range(10):
            case.fill_entity(i, self.near)
            case.put(self.entities[i] + 0x2a, rng.randrange(8), 1)
            case.put(self.entities[i] + 0x2b, rng.choice((rng.choice(STRAIGHT), rng.randrange(32))), 1)
            case.put(self.entities[i] + 0x0a, i if i < 4 else rng.randrange(4), 1)
        for i in range(4):
            for k in range(0, WORK, 4):
                case.put(self.works[i] + k, rng.getrandbits(32))
            for k in range(0, 4 * SLOT, 4):
                case.put(self.slots[i] + k, rng.getrandbits(32))
            case.put(self.works[i] + 0x28, self.entities[i])
        self.e, self.work = self.entities[self.me], self.works[self.me]
        for name in ("keysHeld", "keysPressed"):
            case.put(name, rng.choice((0, rng.getrandbits(16), rng.getrandbits(16), 1 << rng.randrange(16))), 2)

    def byte(self, at, *values, p=0.6, size=1):
        """One of the values with the probability p, else anything."""
        rng = self.rng
        value = rng.choice(values) if rng.random() < p else rng.choice((rng.getrandbits(8 * size), 1 << rng.randrange(8 * size)))
        self.case.put(at, value, size)
        return value

    def set(self, offset, *values, p=0.6, size=1):
        return self.byte(self.work + offset, *values, p=p, size=size)

    def state(self, cpu):
        """All the players and objects at the time of a call: what was written before it has to be the same."""
        at = b"".join(bytes(cpu.main[a - 0x02000000:a - 0x02000000 + n]) for a, n in
                      [(self.entities[0], 0x80 * 10), (self.works[0], WORK * 4)] + [(s, 4 * SLOT) for s in self.slots])
        return zlib.crc32(at)

    def hook(self, name, *masks, label=None, result=None, effect=None, keep=False):
        """Replaces a routine. masks: of the arguments that count. result: None for a routine without one."""
        label = label or name

        def run(cpu, seen):
            seen.append((label, *(cpu.r[i] & m for i, m in enumerate(masks)), self.state(cpu)))
            if effect:
                effect(cpu)
            value = result(cpu) if callable(result) else result
            junk(cpu, keep)
            if value is not None:
                cpu.r[0] = value
        self.case.hooks[name] = run

    def objects(self, chain=None, free=0.8):
        """The object lists: SearchWork finds the objects of the chain one after the other; there is a free object or not."""
        rng, word = self.rng, 0xffffffff
        chain = [self.entities[i] for i in rng.sample(range(4, 8), rng.randrange(4))] if chain is None else chain
        new = self.entities[8] if rng.random() < free else 0
        self.hook("SearchWork", word, word, result=chain[0] if chain else 0)
        self.hook("SearchWorkNext", word, word, result=lambda cpu: dict(zip(chain, chain[1:])).get(cpu.r[0], 0))
        self.hook("GetObjWork", result=new)
        self.hook("GetObjWorkSp", result=new)
        self.hook("RegistObjWork", word, word)
        self.hook("RemoveCheckSlot", word, keep=True)
        return chain

    def animation(self):
        """The animation routines, which give the entity a new frame."""
        frame = [self.rng.randrange(256) for _ in range(4)]

        def effect(cpu):
            for offset, value in zip((0x21, 0x28, 0x29, 0x2f), frame):
                cpu.write(cpu.r[0] + offset, 1, value)
        self.hook(ANIMATE, 0xffffffff, 0xff, effect=effect, keep=True)
        self.hook(INIT_ANIMATION, 0xffffffff, 0xff, 0xff, effect=effect, keep=True)

    def main(self):
        """PlMain, which runs the new action and may change everything."""
        value = self.rng.randrange(256)

        def effect(cpu):
            for offset in (0x14, 0x15, 0x18, 0x2a, 0x0c):
                cpu.write(cpu.r[0] + offset, 1, value)
            for offset in (0x0c, 0x1e, 0x12):
                cpu.write(self.work + offset, 1, value)
        self.hook(MAIN, 0xffffffff, effect=effect, keep=True)

    def moving(self):
        """Steps of an entity, which change its place and its wall flags."""
        rng = self.rng
        walls = [rng.choice((0, 0xffff, rng.getrandbits(16), 0xf << 4 * rng.randrange(4))) for _ in range(2)]
        direction = rng.choice((None, None, None, rng.randrange(32)))  # wind or ice turn the entity

        def step(cpu):
            cpu.write(cpu.r[0] + 0x32, 2, cpu.read(cpu.r[0] + 0x32, 2) + 3)
            cpu.write(cpu.r[0] + 0x2c, 2, walls[1])
            if direction is not None:
                cpu.write(cpu.r[0] + 0x2b, 1, direction)
        self.hook("LinearMoveSlide", 0xffffffff, 0xffffffff, 0xff, effect=step, keep=True)
        self.hook("PlSetWallFlagsCore", 0xffffffff, effect=lambda cpu: cpu.write(cpu.r[0] + 0x2c, 2, walls[0]), keep=True)

    def tiles(self, act, kind=0):
        """Act tile and cell kind: in the original a routine that returns in r1 (the C++ has a C function), which the hooks join."""
        def tile(value, label):
            def run(cpu, seen):
                x, y = (signed(cpu.r[i], 16) for i in (1, 2))
                seen.append((label, cpu.r[0], x, y, self.state(cpu)))
                junk(cpu, not cpu.portable)
                cpu.r[0 if cpu.portable else 1] = value & 0xffffffff
            return run
        for asm, c, value, label in (("GetActTileRelativeR1", "_Z26GetActTileRelativeToEntityP9OBJ_WORK_ss", act, "act tile"),
                                     ("GetCellKindRelativeR1", "_Z27GetCellKindRelativeToEntityP9OBJ_WORK_ii", kind, "cell kind")):
            hook = tile(value, label)
            # The original has the C functions, too, and the portable build the others, but neither uses them here
            self.case.hooks[asm] = self.case.hooks[c] = hook

    def wall(self, chance=0.7):
        """The player stands at a wall, or one bit of it is missing."""
        rng = self.rng
        facing = rng.randrange(4)
        self.case.put(self.e + 0x2a, facing * 2 + rng.randrange(2), 1)
        mask = rom(self.case.symbols["plFacingWallTable"] + 4 * facing, 2)
        flags = mask | rng.getrandbits(16)
        if rng.random() > chance:
            flags &= ~rng.choice([1 << i for i in range(16) if mask >> i & 1])
        self.case.put(self.e + 0x2c, flags, 2)
        return facing

    def item(self):
        """The registers of the item code: slot record, slot number and PlayerData."""
        number = self.rng.randrange(4)
        slot = self.slots[self.me] + SLOT * (3 - number)
        self.case.args = (slot,)
        self.case.registers = {9: number, 10: self.work}
        self.case.put(slot + 1, self.rng.randrange(17), 1)
        self.case.put(slot + 0xa, self.rng.randrange(8), 1)
        return slot


# Item slots

def item_bits(case):
    w = World(case)
    w.item()


def item_object(case):
    w = World(case)
    slot = w.item()
    w.objects()
    w.set(0x2c, 0, w.entities[9], p=1, size=4)
    w.byte(w.entities[9] + 9, 1, 1, 2)


def item_object_once(case):
    w = World(case)
    w.objects()
    case.args = (w.e, case.rng.choice((0x11, 0x11, case.rng.randrange(256))))


FLOORS = (0xab, 0xac, 0xad, 0xb0, 0xb1, 0xb4, 0xb5, 0x1f, 0x20, 0x21, 0x2c, 0x2d, 0, 4, 0xff)


def cancel(case, junk_flags=True):
    w = World(case)
    w.set(0x12, *FLOORS, p=0.8)
    w.set(0x8b, 0, 0x80, 0x10, 0x20, 0x40)
    w.set(0x36, 0x80, 0xffbf, 0xff3f, p=0.7, size=2)
    w.set(2, 1, 0x41, 0x80, 0x3f)
    w.byte(w.e + 0x14, 0x11)
    case.args = (w.e,)
    return w


def item_animation(case):
    w = World(case)
    w.item()
    w.animation()
    return w


def item_motion(case):
    """r3: motion, below 0xa8 with the facing."""
    w = item_animation(case)
    rng = case.rng
    case.args += (rng.getrandbits(32), rng.getrandbits(32), rng.choice((0xa7, 0xa8, 0xa6, 0x70, 0x100, 0x1aa, rng.randrange(0x400))))
    case.put(case.args[0] + 0xa, rng.choice((rng.randrange(8), rng.randrange(256))), 1)


def charge_tap(case):
    w = item_animation(case)
    w.set(0x1b, 8, 0xff, 0xf7, 0)


def buttons(case):
    w = World(case)
    slot = w.item()
    rng = case.rng
    w.byte(slot + 3, 1, 2, 3, 0x80, p=0.8)
    for name in ("keysHeld", "keysPressed"):
        case.put(name, rng.choice((0x800, 0xf7ff, 1, 2, 0xfffe, 0, rng.getrandbits(16))), 2)
    case.args += (rng.getrandbits(32), rng.choice((1 << rng.randrange(16), rng.getrandbits(16))))


# Reach

def facing_wall(case):
    w = World(case)
    w.item()
    w.wall()


def pushing_wall(case):
    w = World(case)
    facing = w.wall()
    key = (0x40, 0x10, 0x80, 0x20)[facing]
    case.put("keysHeld", case.rng.choice((key, 0xffff & ~key, 0, case.rng.getrandbits(16))), 2)
    case.args = (w.e, w.work)


def register_carry(case):
    World(case)
    case.put("data_0212c4e8", case.rng.choice((0, 1, 0x7e, 0x7f, 0x80, 0x81, 0xff, case.rng.randrange(0x80))), 1)
    case.args = (case.entity(5),)


def beside(w, at, other, close=False):
    """Puts an entity in front of another one, or next to the limits of the area."""
    rng, case = w.rng, w.case
    facing = rng.randrange(4)
    case.put(at + 0x2a, facing * 2 + rng.randrange(2), 1)
    along = rng.choice((1, 8, 12, rng.randrange(-3, 40), rng.randrange(-3, 40)))
    across = rng.choice((0, 0, rng.randrange(-30, 30)))
    if close:
        along, across = rng.choice((1, 6, 7, 8, 9, 10, 12, 14, 15, 16, 17)), rng.randrange(-3, 4)
    dx, dy = ((across, -along), (along, across), (across, along), (-along, across))[facing]
    case.put(at + 0x32, w.near[0], 2)
    case.put(at + 0x36, w.near[1], 2)
    case.put(other + 0x32, w.near[0] + dx, 2)
    case.put(other + 0x36, w.near[1] + dy, 2)
    for a in (at, other):
        case.put(a + 0x50, (0xc000 if close and rng.random() < 0.6 else rng.choice((0xc000, 0xc000, 0x4000, 0x8000, 0))) | rng.randrange(4), 2)
        case.put(a + 0x3a, rng.choice((0, 0, 0, rng.randrange(-8, 8))) & 0xffff, 2)


def take_carry(case):
    w = World(case)
    rng = case.rng
    count = rng.choice((0, 1, 2, 3, 5))
    case.put("data_0212c4e8", count, 1)
    for i in range(6):
        other = w.entities[4 + i % 6]
        case.put(case.symbols["data_0212d100"] + 4 * i, 0 if rng.random() < 0.2 else other)
    beside(w, w.e, w.entities[4 + rng.randrange(6)])
    case.args = (rng.getrandbits(32), w.e)


def touchable(w, number):
    """Another player that the item code can take hold of, with one thing wrong in some of the cases."""
    case, rng = w.case, w.rng
    at, work = w.entities[number], w.works[number]
    bind = rng.choice((0, 0, 0x10, 0x20, 0x70)) | rng.choice((0, 0, 0, 1, 2, 3)) | rng.randrange(4) << 2 | rng.choice((0, 0, 0x80))
    for offset in (2, 5, 7, 0x26, 0x27):
        case.put(work + offset, 0, 1)
    case.put(work + 0x36, rng.getrandbits(16) & ~0x1291, 2)
    case.put(at + 0x38, 0)
    case.put(at + 0x3d, 0, 1)
    case.put(at + 0x14, rng.choice((1, 1, 0xb)), 1)
    for _ in range(rng.choice((0, 0, 0, 1, 1, 2))):
        what = rng.randrange(13)
        if what < 5:
            case.put(work + (2, 5, 7, 0x26, 0x27)[what], rng.choice((1, 0x80, rng.randrange(1, 256))), 1)
        elif what == 5:
            case.put(work + 0x36, 1 << rng.choice((0, 4, 7, 9, 12)), 2)
        elif what == 6:
            case.put(at + 0x38, rng.choice((1, 0x10000, 0xffffffff)))
        elif what == 7:
            case.put(work + 0x28, rng.choice((0, w.e)))
        elif what == 8:
            case.put(at + 0x14, rng.choice((0, 2, 3, 10, 12, 0x81)), 1)
        elif what == 9:
            bind |= 1
        else:
            case.put(at + 0x3d, rng.randrange(1, 256), 1)
            case.put(at + 0x14, 1, 1)
    case.put(work + 0x8b, bind, 1)


def players_in_front(w):
    rng = w.rng
    for i in range(4):
        touchable(w, i)
        if i != w.me:
            beside(w, w.e, w.entities[i])
    target = rng.choice([i for i in range(4) if i != w.me])
    beside(w, w.e, w.entities[target], rng.random() < 0.7)  # the facing now is the one for this player
    w.set(0x1e, 0, 0x40, 0x80)
    w.target = target


def player_in_front(case):
    w = World(case)
    players_in_front(w)
    rng = case.rng
    reach = [rng.choice((8, 15, 15, 0x20, 0x20, rng.choice((0, 5, rng.randrange(64))))) for _ in range(2)]
    w.case.args = (w.e, *reach, rng.choice((3, 3, rng.randrange(4))))


def player_to_lift(case):
    w = World(case)
    players_in_front(w)
    w.hook("PlCheckMochiage", 0xffffffff, 0xffffffff, result=case.rng.choice((0, 1, 1, 0x100)))
    case.args = (case.rng.getrandbits(32), w.e)


def object_to_lift(case):
    w = World(case)
    w.item()
    chain = w.objects()
    rng = case.rng
    for other in chain or [w.entities[4]]:
        beside(w, w.e, other)
        w.byte(other + 0x14, 1, p=0.85)
        w.byte(other + 0x64, 0, p=0.8, size=2)
        w.byte(other + 0x1a, 6, 5, 7)


def lift_blocked(case):
    w = World(case)
    w.item()
    w.set(2, 0)
    w.set(0x36, 0, 0xedfe, p=0.5, size=2)


# Actions

def new_state(case):
    w = World(case)
    w.set(0xc, 0, 1, 0xff)
    w.main()
    case.args = (w.e,)


def run_state(case):
    """Entity, PlayerData, action."""
    w = World(case)
    w.main()
    case.args = (w.e, w.work, case.rng.randrange(1, 0x20))


def simple(case):
    """One argument, the entity, and the PlayerData in r1."""
    w = World(case)
    w.set(5, 0)
    w.set(0x1b, 0, 0x48)
    w.set(0x26, 0)
    w.set(0xf, 0)
    w.animation()
    case.args = (w.e, w.work)
    return w


def player_data(case):
    w = World(case)
    case.args = (w.work,)


def knockback(case):
    w = World(case)
    rng = case.rng
    for offset in (2, 5, 0x1e, 0x26):
        w.set(offset, 0, p=0.8)
    w.set(5, 0, 0, 0, 0, 0, 1, 3, 4, 5, p=0.95)
    w.set(0x26, 0, 0, 0, 0, 1, 0x81, 0x11, 2, p=0.95)
    w.set(7, 0, 0x7f, 0x80, 0x20, p=0.8)
    w.set(0xf, 0, 0x80, 0x40, 0x3f, p=0.8)
    w.set(0x12, 0, 0xfe, 0xff, 4, p=0.9)
    w.set(0x14, 0, 1)
    w.set(0x8b, 0, 0x10, 2, 0x8d, p=0.8)
    w.set(0x36, 0x80, size=2)
    w.byte(w.e + 0x14, 1, 1, 1, 1, 3, 9, 0xb, p=0.95)
    w.byte(w.e + 0x42, 0, 1, 2, 0x10, 0x7f, 0x80, 0xff, 0xfe, 0xf0, p=0.9)
    w.byte(w.e + 0x3d, 0, 1, 0x7f, 0x80, 0xff)
    w.moving()
    case.args = (w.e,)


def animation(case):
    w = World(case)
    rng = case.rng
    w.wall()
    wide = rng.random() < 0.1
    if wide:  # only 0 to 7 are used; above that the routine still works, but not its tables by facing (pushing)
        case.put(w.e + 0x2a, rng.randrange(0x58), 1)
    top = rng.choice((0, 3, 5, 0x80))
    for i in range(4):
        slot = w.slots[w.me] + SLOT * i
        w.byte(slot + 0xf, 0, top, max(top - 1, 0), top + 1, p=0.95)
        case.put(slot + 0x10, rng.randrange(0x400), 2)
    w.set(0xe, 0, top, max(top - 1, 0), top + 1, 0xff, 0xff, p=0.95)
    w.set(0x26, 0, 0, 0x80, 0x7f, p=0.9)
    motion = w.set(8, 4, 4, 4, 4, 0x104, 0x54, 0xa7, 0xa8, 0x1b0, p=0.9, size=2)
    w.set(0xb, 1 if wide else 0, p=1 if wide else 0.85)
    w.set(6, 0, 0, 0, 1, 0x7f, 0x80, 0xa0, p=0.95)
    w.byte(w.e + 0x18, 0, 1, 2, 3, 4, 0xff, p=0.9)
    if rng.random() < 0.5:
        case.put("keysHeld", 0xffff, 2)
    if not wide and rng.random() < 0.3:  # pushes against a wall, and no item has a motion
        motion = 4
        for at, value, size in ((8, 4, 2), (0xb, 0, 1), (6, 0, 1), (0x26, 0, 1), (0xe, 0xff, 1)):
            case.put(w.work + at, value, size)
        case.put(w.e + 0x18, rng.randrange(6), 1)
    if rng.random() < 0.5:  # the animation runs already
        case.put(w.e + 0x1b, motion >> 8, 1)
        facing = rng.randrange(8)
        case.put(w.e + 0x2a, facing, 1)
        low = motion & 0xff
        case.put(w.e + 0x23, (low if low >= 0xa8 else low + facing // 2) + rng.choice((0, 0, 1)) & 0xff, 1)
    w.animation()
    case.args = (w.e,)


def input_direction(case):
    w = World(case)
    case.args = (w.e,)


def move_step(case):
    w = World(case)
    w.byte(w.e + 0xb, 0, 0x80, 0x7f, 0xff)
    w.moving()
    case.args = (w.e,)


# Floors

def key_of(rng, known):
    """A key of a list, or one next to it."""
    return rng.choice((rng.choice(known)[0], rng.choice(known)[0], rng.choice(known)[0] + 1, rng.choice(known)[0] - 1, 0, rng.randrange(0x4000)))


def pair_list(case):
    rng = case.rng
    known = [(rng.choice((rng.randrange(1, 9), rng.randrange(1, 0x10000))), rng.choice((0, rng.getrandbits(16)))) for _ in range(rng.randrange(6))]
    for i, (key, value) in enumerate(known + [(0, rng.getrandbits(16)), (rng.randrange(1, 9), 77)]):
        case.put(FREE + 4 * i, key, 2)
        case.put(FREE + 4 * i + 2, value, 2)
    case.args = (rng.choice((rng.randrange(9), rng.choice(known or [(1, 0)])[0])), FREE)


def floor_tile(case):
    case.args = (key_of(case.rng, pairs(case.symbols["plFloorTypeTable"])),)


HANDLERS = re.findall(r"    \.word (\w+)", ACTOR[ACTOR.index("\nplFloorHandlerTable:"):ACTOR.index(".size plFloorHandlerTable")])


def handler(w, name, leaves, change):
    """A floor handler: jumped to with its return address on the stack. It ends there, or in the caller of its caller after a new state."""
    def run(cpu, seen):
        seen.append((name, *cpu.r[:4], w.state(cpu)))
        cpu.write(w.work + 0x11, 1, change)
        keep = cpu.r[0]
        junk(cpu, False)
        cpu.r[0], cpu.r[1] = keep, w.work  # the actions use both afterwards
        for i in (4, 5, 6, 7, 9, 10):
            cpu.r[i] = 0xbad00 + i
        if leaves:
            cpu.r[13] += 4
        cpu.r[14] = cpu.read(cpu.r[13], 4)
        cpu.r[13] += 4
    return run


def floor(case, panel=False):
    w = World(case)
    rng = case.rng
    known = pairs(case.symbols["plFloorTypeTable"])
    act = key_of(rng, known) | rng.choice((0, 0, 0, 0, 0x4000, 0x8000))
    kind = rng.choice((0, 5, 0x176, 0x177, 0x178, 0x179, 0x3fff, 0x4000, 0x4005, 0x8005, 0xc000, rng.getrandbits(16)))
    if panel:
        act = rng.choice([k for k, v in known if v == 4])
        kind = 0x176 + rng.randrange(4)
    x, y = (rng.choice((rng.getrandbits(16), rng.randrange(0x400), rng.randrange(64) * 16 + rng.randrange(6, 11))) for _ in range(2))
    y = rng.choice((y, y & 0xfff0 | rng.choice((12, 13))))
    case.put(w.e + 0x32, x, 2)
    case.put(w.e + 0x36, y, 2)
    if rng.random() < 0.7:
        cell = ((x & 0x3f0) >> 4) + ((y + 3 & 0x3f0) << 2)
        case.put(w.work + 0x22, cell * 2 + rng.choice((0, 0, 0, 0, 2)), 2)
        case.put(w.work + 0x24, (0x4000 if kind & 0x4000 else kind) ^ rng.choice((0, 0, 0, 0, 1)), 2)
    w.set(0x11, 0, 1, 2, 9, 10, 11, 0xfe, 0xff, 0x80, p=0.9)
    w.set(0x32, 0, 1)
    w.tiles(act, kind)
    w.main()
    w.hook("FormationBreak")
    for name in set(HANDLERS) - ({"PlFloorColorPanel", "PlFloorClearType"} if panel else set()):
        case.hooks[name] = handler(w, name, rng.random() < 0.5, rng.randrange(256))
    case.args = (w.e,)
    return w


def any_floor(case):
    (floor if case.rng.random() < 0.6 else floor_panel)(case)


def floor_panel(case):
    """The color panel of another player, which is a hole: the real handler goes on in PlFloorHole."""
    w = floor(case, True)
    rng = case.rng
    w.byte(w.e + 0x14, 1, 1, 1, 9, 0xb, 3, p=0.95)
    w.byte(w.e + 0x38, 0, p=0.95, size=4)
    w.set(0xf, 0, 0x3f, p=0.95)
    w.set(2, 0, p=0.95)
    w.set(0x14, 0, p=0.95)
    w.set(0x36, 0, 0x80, size=2)
    w.set(0x8b, *range(16), p=0.9)
    middle(w)


def middle(w):
    for offset in (0x32, 0x36):
        place = w.rng.randrange(64) * 16 + w.rng.choice((5, 6, 7, 8, 9, 10, 11, w.rng.randrange(16)))
        w.case.put(w.e + offset, place | w.rng.choice((0, 0, 0x8000, 0xfc00)), 2)
        w.case.put(w.e + offset - 2, w.rng.choice((0, 0x2800, 0x27ff, 0xd800, 0xd7ff, w.rng.getrandbits(16))), 2)


def hole(case):
    w = World(case)
    rng = case.rng
    middle(w)
    w.byte(w.e + 0x14, 1, 1, 1, 3, p=0.95)
    w.set(0x11, 0, 1, 4, 5, 8, 9, 10, 11, 12, 13, p=0.9)
    w.set(0x36, 0, 0x80, size=2)
    w.hook("FormationBreak")
    w.main()
    case.args = (w.e, w.work)


def ledge(case):
    w = World(case)
    rng = case.rng
    facing = w.wall(0.9)
    lists = rom(case.symbols["plLedgeTileLists"] + 4 * rng.choice((facing, facing, facing, facing, rng.randrange(4))), 4)
    w.tiles(key_of(rng, pairs(lists)) if rng.random() < 0.4 else rng.choice(pairs(lists))[0])
    state = facing * 2 + rng.choice((0, 0, 0, 1))
    case.put(w.e + 0x2a, state, 1)
    direction = rng.choice((state * 4, state * 4, rng.randrange(32)))
    case.put(w.e + 0x2b, direction, 1)
    w.set(0x1e, 0, 0, 0, 0x40, p=0.9)
    w.set(0x26, 0, p=0.9)
    w.set(0x36, 0, 0xfbfb, 0x400, 0x404, 4, p=0.9, size=2)
    w.set(0x1b, 0, 0xbf, 0x40, p=0.9)
    w.set(0xd, direction, direction, direction, direction, 0xff, 0x80 | direction, p=0.95)
    if rng.random() < 0.1:  # no key is held, and the direction is the same odd value
        case.put(w.e + 0x2b, 0xff, 1)
        case.put(w.work + 0xd, 0xff, 1)
    w.set(0xb, 0)
    w.byte(w.e + 0x18, 0, 2, 3, 4, 0xff, p=0.9)
    w.main()
    case.args = (w.e, w.work)


def upper_floor(case):
    w = World(case)
    w.item()
    rng = case.rng
    w.byte(w.e + 0x50, 0, 0x4000, 0x7fff, 0x8000, 0xc000, p=0.8, size=2)
    w.byte(w.e + 0x36, 0, 3, 4, 9, 10, p=0.3, size=2)
    w.hook("_Z24GetCellKindAtWorldCoordsiit", 0xffffffff, 0xffffffff, 0xffff,
           result=rng.choice((0xcc, 0xcd, 0xce, 0xcf, 0xd0, 0xd1, 0x40cd, rng.getrandbits(16))))
    w.hook("GetSetWork", 0xffffffff, 0xffffffff, 0xffffffff, result=rng.choice((0, w.entities[8], w.entities[8])))
    case.args = (rng.getrandbits(32),)


def hit_cell(case):
    """The answer is the zero flag."""
    w = World(case)
    rng = case.rng
    answer, place = rng.randrange(2), rng.random()

    def hook(name, count):
        def run(cpu, seen):
            seen.append((name, *cpu.r[:count]))
            junk(cpu, True)
            cpu.z = 1 - answer
        return run
    case.hooks["HitCellAtEntity"], case.hooks["HitCell"] = hook("at entity", 2), hook("cell", 4)
    case.args = (w.e, rng.randrange(256), rng.getrandbits(16), rng.getrandbits(16))


# Boots

def boots(case):
    w = World(case)
    rng = case.rng
    players_in_front(w)
    other = w.target
    mine = rng.choice((0x40, 0x40, 0x40, 0xc0, 0xc0, 0xc0, 0x60, 0x60, 0x50, 0xd0, 0xe0, 0x20, rng.getrandbits(8)))
    case.put(w.work + 0x1e, mine, 1)
    case.put(w.works[other] + 0x1e, rng.choice((0x60, 0x60, 0x60, 0x70, 0x40, 0x10, 0)), 1)
    pushed = other
    case.put(w.e + 0x60, w.works[pushed])
    case.put(w.e + 0x64, w.works[pushed])
    case.put(w.e + 0x60, w.works[rng.randrange(4)]) if rng.random() < 0.2 else None
    if mine & 0x80:  # the player that is pushed exists
        case.put(w.works[other] + 0x28, w.entities[other])
    w.byte(w.works[other] + 0x26, 0, p=0.95)
    w.byte(w.entities[other] + 0x14, 1, 1, 1, 1, 1, 0xb, 2, p=1)
    w.set(0xf, 0, 0x7f, 0x80)
    w.objects([])
    w.moving()
    w.main()
    w.animation()
    slope = pairs(case.symbols["plSlopeTiles"])
    facing = next(value for at, _, value in reversed(case.memory) if at == w.e + 0x2a) // 2
    w.tiles(rng.choice((key_of(rng, slope), rng.choice(slope)[0], next((k for k, v in slope if v == facing + 1), 0))))
    wanted = rom(case.symbols["wallMasksByDirection"] + 2 * (facing * 8), 2)
    case.put(w.e + 0x2c, rng.choice((wanted, wanted | rng.getrandbits(16), wanted & ~(1 << rng.randrange(16)), rng.getrandbits(16))), 2)
    case.args = (w.e,)


# Registers that the analysis names and no caller uses. The item code: PlUpdateItems takes r0 and r1 from the stack after every step.
ITEM = ("r1", "r2", "r3")
KEEPS_R1 = ("r2", "r3")
LEAVES = ("r2", "r3", "r1/stay")  # r3 comes from calls through tables, r1 is the PlayerData unless the routine leaves its caller

TESTS = {  # routine: (generator, cases, compare the result; for ":asm" the registers to leave out)
    "PlSetSlotAttackBits:asm": (item_bits, 100, KEEPS_R1),
    "PlSetSlotMoveLock:asm": (item_bits, 100, KEEPS_R1),
    "PlClearSlotMoveLock:asm": (item_bits, 100, KEEPS_R1),
    "PlSetSlotFacingLock:asm": (item_bits, 100, KEEPS_R1),
    "PlClearSlotFacingLock:asm": (item_bits, 100, KEEPS_R1),
    "PlEndItem:asm": (item_bits, 150, ITEM),
    "PlEndItemAndReturn:asm": (item_bits, 150, ITEM),
    "PlCanCreateItemObj:asm": (item_object, 300, ITEM),
    "gba_L_02089310:asm": (item_object, 200, KEEPS_R1),
    "gba_L_02089320:asm": (item_object, 400, ("r1/ne", "r3")),
    "PlSetWeaponObj:asm": (item_object, 400, ITEM),
    "PlEnsureSwordObj:asm": (item_object, 400, ITEM),
    "PlCreateItemObjOnce": (item_object_once, 300, True),
    "_Z13PlCancelItemsP9OBJ_WORK_": (cancel, 800, False),
    "PlCancelItemsCore:asm": (cancel, 300, KEEPS_R1),
    "PlItemAnimate:asm": (item_animation, 100, KEEPS_R1),
    "PlItemSetMotion:asm": (item_motion, 300, KEEPS_R1),
    "PlItemInit:asm": (item_animation, 300, ITEM),
    "gba_L_0208950c:asm": (buttons, 200, KEEPS_R1),
    "gba_L_020894ec:asm": (buttons, 300, KEEPS_R1),
    "PlIsItemButtonHeld:asm": (buttons, 300, KEEPS_R1),
    "gba_L_020897c0:asm": (charge_tap, 200, KEEPS_R1),
    "PlCheckFacingWall:asm": (facing_wall, 400, ITEM),
    "PlCheckPushingWallCore:asm": (pushing_wall, 400, ITEM),
    "_Z19RegisterCarryEntityP9OBJ_WORK_": (register_carry, 100, False),
    "gba_L_0208955c:asm": (take_carry, 600, ("r1/ne", "r3")),
    "gba_L_020895b4:asm": (player_to_lift, 1000, ("r1/ne", "r3")),
    "PlFindPlayerInFront:asm": (player_in_front, 1500, ("r1/ne",)),
    "PlFindNextPlayerInFront:asm": (player_in_front, 1500, ("r1/ne",)),
    "gba_L_0208975c:asm": (object_to_lift, 800, ("r3",)),
    "gba_L_020897ac:asm": (lift_blocked, 300, ("r1",)),
    "PlCheckNewState:asm": (new_state, 200, LEAVES),
    "gba_L_02089978:asm": (run_state, 100, ITEM),
    "PlSetNormalAction:asm": (simple, 50, ("r2",)),
    "PlSetRideAction:asm": (simple, 50, ("r2",)),
    "PlNextSubAction:asm": (simple, 50, ("r2",)),
    "PlSetNormalAction": (simple, 50, False),
    "PlSetRideAction": (simple, 50, False),
    "PlNextSubAction": (simple, 50, False),
    "PlClearHeldObject": (player_data, 50, False),
    "PlClearHeldObjectCore:asm": (simple, 50, KEEPS_R1),
    "_Z15PlResetToNormalP9OBJ_WORK_": (simple, 300, False),
    "PlResetToNormalCore:asm": (simple, 300, ITEM),
    "PlStopMoveThisFrame:asm": (simple, 50, ("r3",)),
    "PlUpdateKnockback:asm": (knockback, 3000, ITEM),
    "PlUpdateAnimation:asm": (animation, 3000, ITEM),
    "PlReadInputDirection:asm": (input_direction, 200, ITEM),
    "PlMoveStep": (move_step, 200, False),
    "SearchPairList:asm": (pair_list, 300, ("r1", "r2")),
    "LookupPairValue": (pair_list, 300, True),
    "GetFloorTypeForActTile": (floor_tile, 300, True),
    "PlRunFloorHandler:asm": (any_floor, 2500, LEAVES),
    "PlFloorHole:asm": (hole, 1500, ()),
    "PlCheckLedgeJump:asm": (ledge, 2500, LEAVES),
    "PlCheckJumpToUpperFloor:asm": (upper_floor, 600, ITEM),
    "CheckHitCellAtEntity": (hit_cell, 50, True),
    "_Z12CheckHitCellP9OBJ_WORK_itt": (hit_cell, 50, True),
    "PlUpdateBootsDash:asm": (boots, 4000, LEAVES),
}
JUMPED = {"PlFloorHole"}  # not called, but jumped to, with its return address on the stack
