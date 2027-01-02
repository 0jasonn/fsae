"""Random cases for gba_enemy_main.cpp and gba_enemy_spawn.cpp."""
import random
import struct
from functools import lru_cache
from pathlib import Path

FREE = 0x02300000           # free memory: the act tile table, tables and lists of a case
TABLE, LIST = FREE + 0x10000, FREE + 0x11000
HANDLERS = ("AddRupee", "MoveDir", "ObjPosCopy", "SoundReq", "YureSet", "KemuriSet")  # stand in for the functions of an enemy
HAZARD_FUNCTIONS = ("func_02085bc4", "gba_L_02085bc8", "gba_L_02085bcc")
OFFSETS = (0x09, 0x14, 0x17, 0x1e, 0x29, 0x2b, 0x3c, 0x3d, 0x41, 0x42, 0x43, 0x45, 0x50, 0x51, 0x5c, 0x6b, 0x6c, 0x6d)


def record(name, arguments, entity, result=None, change=None):
    """Stands in for a routine: remembers its arguments and the entity at that moment, and leaves junk in r0 to r3. change: the chance
    that it changes the entity."""
    def run(cpu, seen):
        seen.append((name, tuple(cpu.r[:arguments]), tuple(cpu.read(entity + i, 4) for i in range(0, 0x80, 4))))
        rng = random.Random(f"{change} {len(seen)}")
        for offset in OFFSETS if change else ():
            if rng.random() < change:
                cpu.write(entity + offset, 1, rng.choice((0, 1, rng.randrange(256))))
        cpu.r[:4] = [rng.getrandbits(32) for _ in range(4)]
        cpu.r[12] = rng.getrandbits(32)
        if result is not None:
            cpu.r[0] = result
    return run


def enemy(case, change=None):
    """A random enemy whose fields often have the values that matter, with its functions replaced."""
    rng, at = case.rng, case.entity(0)
    for i in range(0, 0x80, 4):
        case.put(at + i, rng.getrandbits(32))
        case.put(case.entity(1) + i, rng.getrandbits(32))
    for offset in (0x14, 0x15, 0x42, 0x43, 0x6b):
        case.put(at + offset, rng.choice((0, 0, 0, 1, rng.randrange(256))), 1)
    case.put(at + 0x09, rng.randrange(0x30), 1)
    case.put(at + 0x17, rng.choice((0, 1, 2, 32, rng.randrange(256))), 1)
    case.put(at + 0x3c, rng.choice((0, 0, 0x7f, 0x80, rng.randrange(256))), 1)
    case.put(at + 0x3d, rng.choice((0, 1, 2, 0x7f, 0x80, 0xff, 0xfe, rng.randrange(256))), 1)
    case.put(at + 0x41, rng.choice((0, 0x7f, 0x80, rng.randrange(256))), 1)
    case.put(at + 0x45, rng.choice((0, 0, 1, rng.randrange(256))), 1)
    case.put(at + 0x48, case.symbols["plHitbox"])
    case.put(at + 0x4c, case.entity(1))
    case.put(at + 0x5c, rng.choice((0x55, 0xffff, 0xffaa | 0x15, 0x55 ^ 1 << rng.randrange(8), rng.getrandbits(16))), 2)
    case.put(at + 0x6c, rng.choice((0, 1, 1, 2, 0x100, 0x101, 0x4b0, rng.getrandbits(16))), 2)
    case.put(case.symbols["data_0212c540"], rng.getrandbits(16), 2)
    case.put(case.symbols["data_0212c540"] + 2, rng.choice((0, 1, 2, 4, 7, 8, rng.getrandbits(16))), 2)
    case.put("encntSpawnCount", rng.choice((0, 255, rng.randrange(256))), 1)
    case.put("frameCounter", rng.getrandbits(16), 2)
    case.put("data_0212c520", rng.choice((0, 0, 1, 0x100)), 2)
    for name in HANDLERS + HAZARD_FUNCTIONS:
        case.hooks[name] = record(name, 1, at, change=change)
    case.hooks["_Z25UpdateAnimationFourFramesP9OBJ_WORK_"] = record("animation", 1, at)
    case.hooks["_Z10DrawEntityP9OBJ_WORK_"] = record("draw", 1, at)
    case.hooks["PutObjWork"] = record("put", 1, at)
    case.args = (at,)
    return at


def handlers(case, count=6):
    """A table of the enemy's functions."""
    for i, name in enumerate(case.rng.sample(HANDLERS, count)):
        case.put(TABLE + 4 * i, case.symbols[name])
    return TABLE


def plain(case):
    enemy(case)


def enemy_main(case):
    rng = case.rng
    at = enemy(case, rng.random() * 0.5)
    kind = rng.randrange(0x30)
    case.put(at + 9, kind, 1)
    for i in range(0x30):
        case.put(case.symbols["enemyMainTable"] + 4 * i, case.symbols[HANDLERS[(i ^ kind) % 6]])
    case.hooks["EnemyInit"] = record("init", 1, at, rng.choice((0, 0, 1, 0x80000000)))


def hazard(case, values=(0, 1, 2, 3)):
    at = enemy(case, 0.2)
    case.hooks["GetTileHazardType"] = record("hazard", 1, at, case.rng.choice(values), case.rng.random() * 0.5)
    return at


def run_hazard(case):
    rng = case.rng
    at = enemy(case)
    case.put(at + 0x29, rng.choice((0x40, 0xbf, rng.randrange(256))), 1)
    case.args = (at, rng.choice((1, 1, 1, 2, 3)))


def with_handlers(case):
    at = enemy(case)
    case.args = (at, handlers(case))


def calm(case, at):
    """Nothing going on, so that the life time counts."""
    for offset in (0x41, 0x42, 0x43):
        case.put(at + offset, 0, 1)
    case.put(at + 0x45, 4, 1)


def next_function(case):
    rng = case.rng
    at = enemy(case)
    if rng.random() < 0.8:
        calm(case, at)
    if rng.random() < 0.6:  # the end of the time, with at most one reason to stay
        case.put(at + 0x6c, 1, 2)
        reason = rng.randrange(5)
        case.put(at + 0x6b, rng.choice((1, 0x80)) if reason == 0 else 0, 1)
        case.put(at + 0x3c, rng.choice((0x7f, 0, 0x40)) if reason == 1 else rng.choice((0x80, 0x89, 0xff)), 1)
        case.put(at + 0x5c, rng.getrandbits(16) & ~(1 << 2 * rng.randrange(4)) if reason == 2 else 0x55 | rng.getrandbits(16), 2)


def function_handler(case):
    at = hazard(case, (0, 0, 0, 0, 1, 2, 3))
    if case.rng.random() < 0.5:
        calm(case, at)
    case.args = (at, handlers(case))


def confused(case):
    at = enemy(case)
    case.put(at + 0x43, case.rng.choice((0, 1, 59, 60, 61, 62, 240, case.rng.randrange(256))), 1)
    case.hooks["_Z13UpdateGravityP9OBJ_WORK_i"] = record("gravity", 2, at)


def sort_priority(case):
    """Its two callers set 0 and 2."""
    at = enemy(case)
    case.args = (at, case.rng.randrange(4))


def sound(case):
    """Entity in r0, sound in r2; also the real EnqueueSFX."""
    at = enemy(case)
    case.hooks["_Z15SoundReqClippedP9OBJ_WORK_m"] = record("sound", 2, at)
    case.args = (at, case.rng.getrandbits(32), case.rng.randrange(0x400))


def put_random(case, low):
    """Sets randomSeed so that the next Random() has this low byte."""
    value = case.rng.getrandbits(24) << 8 | low
    case.put("randomSeed", (value << 13 | value >> 19) * 0xaaaaaaab & 0xffffffff)  # the inverse of times 3


def weighted(case):
    """Lists that add up to 256 or more, after a few entries or many."""
    rng = case.rng
    total, i, limits = 0, 0, [0, 255]
    while total < 256:
        weight = rng.choice((0, 1, 255, rng.randrange(256), rng.randrange(40)))
        case.put(LIST + i, weight, 1)
        total, i = total + weight, i + 1
        limits += [total - 1 & 0xff, total & 0xff]
    put_random(case, rng.choice((rng.choice(limits), rng.randrange(256))))
    case.args = (LIST,)


def random_player(case):
    """1 to 4 players; the assembly reads in front of or behind its table for other numbers."""
    put_random(case, case.rng.choice((0x3f, 0x40, 0x55, 0x56, 0x7f, 0x80, 0xaa, 0xab, 0xbf, 0xc0, case.rng.randrange(256))))
    case.put("gameState", case.rng.randint(1, 4), 1)


@lru_cache
def ids(table):
    """A list of 16-bit ids of the normal build, which ends with 0xffff."""
    data, out = Path("build/eur/build/arm9.bin").read_bytes(), []
    for (value,) in struct.iter_unpack("<H", data[table - 0x02004000:][:0x400]):
        if value == 0xffff:
            return out
        out.append(value)


def init_from_entry(case):
    """A placement entry. Only the formats 0 to 4 exist, the assembly jumps to an address behind its table for the others."""
    rng = case.rng
    at = enemy(case)
    objects, enemies = (ids(case.symbols[n]) for n in ("absPosObjIds", "absPosEnemyIds"))
    place = rng.choice((0, 1, 2, 2, 2, 3, 4))
    kind = rng.choice((3, 3, 6, 6, rng.randrange(12)))
    number = rng.choice((rng.choice(objects), rng.choice(enemies), objects[-1], enemies[-1], enemies[0], objects[0], rng.randrange(0x200)))
    if rng.random() < 0.1:
        number ^= 0x100  # only its low byte goes into the entity, but the lists see all of it
    area = rng.randrange(8)
    entry = (place << 13 | kind << 9 | number, *(rng.getrandbits(16) for _ in range(3)))
    for i, value in enumerate(entry):
        case.put(LIST + 2 * i, value, 2)
    for i in range(16):
        case.put(case.symbols["areaOrigins"] + 2 * i, rng.getrandbits(16), 2)
    for offset in (0x12, 0x18, 0x1a):
        case.put(case.symbols["mapState"] + offset, rng.choice((0, 0xe, 0x8000, rng.getrandbits(16))), 2)
    case.put(at + 0x50, rng.choice((0, 0, 0xe, 0x3fff, 0x4000, 0x8000, rng.getrandbits(16))), 2)

    # A random set: its length, then the cells
    count = rng.choice((1, 2, 3, 7, 8, 9, 12))
    cells = [rng.choice((rng.randrange(0x1000), rng.randrange(0x40), 0xfff)) for _ in range(count)]
    case.put(LIST + 0x100, count, 2)
    full = rng.choice((0, 0.3, 0.6, 0.9, 1))
    for i, cell in enumerate(cells):
        case.put(LIST + 0x102 + 2 * i, cell, 2)
    for cell in {c ^ side for c in cells for side in (0, 1)}:  # the assembly looks at both cells of a pair
        for name in ("bgBuffLayer1", "bgBuffLayer2"):
            case.put(case.symbols[name] + 0x2004 + cell, rng.choice((1, 0xff, 0x10)) if rng.random() < full / 2 or full == 1 else 0, 1)
    record_at = LIST + 0x200
    case.put(record_at, LIST + 0x100)
    case.put(record_at + 4, rng.getrandbits(32))
    case.put(record_at + 8, rng.choice((0, count - 1, rng.randrange(count), rng.randrange(count), count)), 2)
    case.hooks["GetCellsInRandomSet"] = record("set", 3, at, rng.choice((0, record_at, record_at, record_at, record_at)))
    case.hooks["RegistObjWork"] = record("regist", 2, at)
    case.put("data_02171e10", FREE)
    if rng.random() < 0.5:
        case.hooks["_Z21ResolveCollisionLayerP9OBJ_WORK_"] = record("layer", 1, at, at)  # the real one returns the entity too
    case.args = (at, LIST, area)


TESTS = {  # routine: (generator, cases, compare the result; for ":asm" the registers to leave out)
    "EnemyMain": (enemy_main, 600, False),
    "_Z20ApplyEnemyEventFlagsP9OBJ_WORK_": (plain, 400, False),
    "_Z16EnemyCheckHazardP9OBJ_WORK_": (hazard, 400, True),
    "_Z14RunEnemyHazardP9OBJ_WORK_i": (run_hazard, 400, False),
    "_Z16GenericKnockbackP9OBJ_WORK_PKv": (with_handlers, 400, False),
    "EnemyVanish": (plain, 50, False),
    "GetObjNextFunction": (plain, 600, True),
    "_Z15GetNextFunctionP9OBJ_WORK_": (next_function, 800, True),
    "_Z20EnemyFunctionHandlerP9OBJ_WORK_PKv": (function_handler, 1500, False),
    "_Z15GenericConfusedP9OBJ_WORK_": (confused, 400, False),
    "UpdateIframes": (plain, 600, False),
    "UpdateIframes:asm": (plain, 100, ("r3",)),  # r3 reaches the bx of TamaMain to the function of the object, which takes no r3
    "SetSortPriority:asm": (sort_priority, 200, ("r3",)),  # r3 is only named through the return of a routine from a table
    "EnqueueSFXKeepEntity:asm": (sound, 200, ()),
    "gba_L_02085654:asm": (sound, 200, ()),
    "_Z22GetWeightedRandomIndexm": (weighted, 800, True),
    "_Z20GetRandomPlayerIndexv": (random_player, 800, True),
    "_Z16InitObjFromEntryP9OBJ_WORK_PKth": (init_from_entry, 2500, True),
}
