"""Random cases for gba_cell_hit.cpp and gba_cell_slots.cpp."""
import random
import re
from functools import lru_cache
from pathlib import Path

PLAYERS = 4                       # entities 0 to 3 are the players, 4 to 7 other objects
OBJECTS = 8
HITBOXES = 120                    # pool entry where the hitboxes of a case stand
WORK = 0x94                       # size of PlayerData
SLOTS, SLOT = 16, 0x90
HANDLER = re.compile(r"(_Z\d+hit_\w+P9OBJ_WORK_S0_h|hit_none|hit_shield)$")
HIT_TYPES, LAST_INDEX = 0x49, 0x48 * 64 + 0x3b  # rows of hitHandlerIndex, its last entry


def near_limit(rng, reach):
    """A distance that is likely to be just inside or outside of -reach to reach."""
    return rng.choice((0, rng.randint(-reach, reach), rng.randint(-reach, reach), -reach - 1, -reach, -reach + 1, reach - 1, reach, reach + 1,
                       rng.randint(-300, 300)))


def world(case, spread=True):
    """Four players and four other objects with valid pointers. Returns the hitboxes as (x, y, half width, half height, half z)."""
    rng, boxes = case.rng, []
    middle = rng.choice(((0x200, 0x200), (0x200, 0x200), (0x8000, 0x7ff8), (0xfffc, 4)))  # also where the sign or the carry changes
    layer = rng.choice((0x4000, 0x8000, 0xc000))
    for i in range(OBJECTS):
        at, box = case.entity(i), case.entity(HITBOXES) + 12 * i
        case.fill_entity(i)
        shape = [rng.choice((0, rng.randint(-12, 12), rng.randint(-128, 127))), rng.choice((0, rng.randint(-12, 12), rng.randint(-128, 127))),
                 rng.choice((0, 6, rng.randint(1, 20), rng.choice((128, 200, 255)))), rng.choice((0, 6, rng.randint(1, 20), 255)),
                 rng.choice((0, 5, rng.randrange(40), rng.randrange(256)))]
        boxes.append(shape)
        for offset, value in zip((0, 1, 6, 7, 8), shape):
            case.put(box + offset, value & 0xff, 1)
        case.put(at, case.symbols["objListHeads"] + 8 * 7)
        case.put(at + 0x04, case.symbols["objListHeads"] + 8 * 7)
        case.put(at + 0x08, 1 if i < PLAYERS else rng.choice((3, 3, 4, 6, 8, 8, 8)), 1)
        case.put(at + 0x09, rng.choice((0, 1, 2, 3, 9, 9, rng.randrange(0x20))), 1)
        case.put(at + 0x0a, i if i < PLAYERS else rng.randrange(PLAYERS), 1)
        case.put(at + 0x0b, rng.randrange(4), 1)
        case.put(at + 0x14, rng.choice((1, 1, 3, rng.randrange(20))), 1)
        case.put(at + 0x2a, rng.randrange(4), 1)
        case.put(at + 0x2b, rng.randrange(0x20), 1)
        for axis, offset in ((0, 0x32), (1, 0x36)):
            case.put(at + offset, middle[axis] + (near_limit(rng, 12) if spread else 0) & 0xffff, 2)
        case.put(at + 0x3a, rng.choice((0, 0, 0, near_limit(rng, 10))) & 0xffff, 2)
        case.put(at + 0x48, box)
        case.put(at + 0x50, rng.choice((layer, layer, layer, 0xc000, rng.getrandbits(2) << 14)) | rng.choice((0, 1, rng.getrandbits(14))), 2)
        for offset in (0x4c, 0x54, 0x58, 0x60):
            case.put(at + offset, case.entity(rng.randrange(OBJECTS)))
    for i in range(PLAYERS):
        work = case.symbols["playerWork"] + WORK * i
        for k in range(0, WORK, 4):
            case.put(work + k, rng.choice((0, rng.getrandbits(32))))
        case.put(work + 0x02, rng.choice((0, 0, 0x20, 0xdf, rng.randrange(256))), 1)
        case.put(work + 0x0c, rng.choice((0, 0, rng.randrange(0x14))), 1)
        case.put(work + 0x14, rng.choice((0, 0, 0, 1, rng.randrange(256))), 1)
        case.put(work + 0x26, rng.choice((0, 0, 8)), 1)
        case.put(work + 0x28, case.entity(i))
        case.put(work + 0x2c, rng.choice((0, case.entity(rng.randrange(PLAYERS, OBJECTS)))))
        case.put(work + 0x36, rng.choice((0, 0, 0x80, 1 << rng.randrange(16), 0xffff ^ 0x1051, rng.getrandbits(16))), 2)
        case.put(work + 0x8b, rng.choice((0, 0, 0xef, 0x10, rng.randrange(256))), 1)
        case.put(work + 0x90, case.entity(rng.randrange(PLAYERS, OBJECTS)))
    heads = case.symbols["objListHeads"]
    for i in range(8):
        case.put(heads + 8 * i, heads + 8 * i)
        case.put(heads + 8 * i + 4, heads + 8 * i)
    case.put("gameState", rng.choice((1, 2, 3, 4)), 1)
    for i in range(4):
        case.put(case.symbols["gameState"] + 0x60 + i, rng.randrange(1, 64), 1)
        case.put(case.symbols["gameState"] + 0x64 + i, rng.randrange(3, 9), 1)
    return boxes


def meet(case, boxes, a, b, same_y=False):
    """Puts object b where its hitbox just touches the one of a, or just does not."""
    rng, first, second = case.rng, boxes[a], boxes[b]
    flags = [rng.choice((0x80, 0x80, 0xc0)) | rng.randrange(0x40) for _ in range(2)]
    at = [case.entity(a), case.entity(b)]
    x, y, z = rng.choice((0x200, 0x8000, 4, 0xfffc)), rng.choice((0x200, 0x8000, 4, 0xfffc)), rng.choice((0, 0, 20, -0x7ff0))
    reach_x = first[2] + second[2]
    reach_y = rng.choice((first[2] + second[2], first[3] + second[3])) if same_y else first[3] + second[3]
    reach_z = sum(box[4] if flag & 0x10 else 5 for box, flag in zip((first, second), flags))
    close = rng.random() < 0.6  # all three axes inside
    distance = [rng.randint(-r, r) if close else near_limit(rng, r) for r in (reach_x, reach_y, reach_z)]
    if rng.random() < 0.3:      # exactly one axis at its limit
        axis = rng.randrange(3)
        distance = [rng.randint(-r, r) for r in (reach_x, reach_y, reach_z)]
        distance[axis] = rng.choice((-1, 1)) * ((reach_x, reach_y, reach_z)[axis] + rng.choice((0, 1)))
    other = (x + first[0] - second[0] - distance[0], y + first[1] - second[1] - distance[1], z - distance[2])
    for address, flag, place in zip(at, flags, ((x, y, z), other)):
        case.put(address + 0x3c, flag, 1)
        for offset, value in zip((0x32, 0x36, 0x3a), place):
            case.put(address + offset, value & 0xffff, 2)


def ring(case, used, counts=None):
    """Collision slots with the given objects, in a random order; some at the front were added with AddCheckSlotFirst."""
    rng, first = case.rng, case.symbols["checkSlots"]
    order = rng.sample(range(SLOTS), len(used))
    if len(used) == SLOTS - 1 and rng.random() < 0.5:  # only the last slot is free
        order = rng.sample(range(SLOTS - 1), SLOTS - 1)
    for slot in range(SLOTS):
        for k in range(0, SLOT, 4):
            case.put(first + slot * SLOT + k, rng.getrandbits(32))
        case.put(first + slot * SLOT + 8, 0)
    at = [first + slot * SLOT for slot in order]
    case.put("checkListHead", at[0])
    front = rng.choice((0, 1, 2, 3, rng.randrange(len(used) + 1)))
    for i, slot in enumerate(at):
        case.put(slot, at[i - 1])
        case.put(slot + 4, at[(i + 1) % len(at)])
        case.put(slot + 8, used[i])
        case.put(slot + 0xc, rng.randrange(33) if counts is None else counts, 1)
        case.put(slot + 0xd, rng.choice((1, 1, 1, 2)) if i < front else 0, 1)
    return at


def hit_handler(name, seed):
    """Stands in for a hit handler: any answer, and changes to the two entities."""
    def run(cpu, seen):
        seen.append((name, cpu.r[0], cpu.r[1], cpu.r[2]))
        rng = random.Random(f"{seed} {len(seen)}")
        for at in cpu.r[:2]:
            for offset in (0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x43):
                if rng.random() < 0.3:
                    cpu.write(at + offset, 1, rng.randrange(256) if offset not in (0x3f, 0x40) else rng.randrange(0x38))
        if rng.random() < 0.1:  # moves one of them, as PushOutEntity does
            cpu.write(cpu.r[rng.randrange(2)] + 0x32, 2, rng.getrandbits(16))
        cpu.r[:4] = [rng.choice((0, 1, 1, 2, 2, 3, 0x100, 0x80000000))] + [rng.getrandbits(32) for _ in range(3)]
        cpu.r[12] = rng.getrandbits(32)
    return run


@lru_cache
def handler_kinds(table):
    """For each hit handler the combinations (hit type, hurt type) that select it, from hitHandlerIndex of the normal build."""
    data, kinds = Path("build/eur/build/arm9.bin").read_bytes(), {}
    for i, handler in enumerate(data[table - 0x02004000:][:LAST_INDEX + 1]):
        kinds.setdefault(handler, []).append((i >> 6, i & 63))
    return [kinds[k] for k in sorted(kinds)]


def sound_request(cpu, seen):
    """Stands in for SoundReq, which needs the sound archive."""
    seen.append(("SoundReq", cpu.r[0]))
    cpu.r[:4] = [0x5a5a0000 + i for i in range(4)]


def hit_pairs(case, hooked):
    rng = case.rng
    boxes = world(case)
    for i in range(OBJECTS):
        at = case.entity(i)
        kind = rng.randrange(HIT_TYPES)
        hurt = rng.choice((rng.randrange(0x40), rng.randrange(0x40), rng.randrange(256)))
        if kind * 64 + 255 > LAST_INDEX:
            hurt = rng.randrange(0x3c)
        if kind >= 0x45:  # the other side can have a hurt type up to 255
            kind = 0x44
        if rng.random() < 0.2:  # a hurt type above 63 reaches into the rows of the next hit types
            kind, hurt = rng.randrange(1, 0x44), rng.randrange(0x40, 0x100)
        case.put(at + 0x3f, kind, 1)
        case.put(at + 0x40, hurt, 1)
        case.put(at + 0x3d, rng.choice((0, 0, 0, 0, rng.randrange(256))), 1)
        case.put(at + 0x43, rng.choice((0, 0, 0, 0, rng.randrange(256))), 1)
        case.put(at + 0x44, rng.randrange(0x20), 1)
        case.put(at + 0x45, rng.choice((1, 4, 0x40, rng.randrange(256))), 1)
        case.put(at + 0x70, rng.choice((0, 0, rng.getrandbits(32))))
    order = rng.sample(range(OBJECTS), OBJECTS)
    at = ring(case, [case.entity(i) for i in order[:rng.choice((1, 2, 4))]], counts=0)
    for number, slot in enumerate(at):
        count = rng.choice((1, 1, 2, 3))
        case.put(slot + 0xc, count, 1)
        for k in range(count):
            case.put(slot + 0x10 + 4 * k, case.entity(rng.choice([i for i in range(OBJECTS) if i != order[number]])))
        if number == 0:
            other = rng.choice(order[len(at):])
            case.put(slot + 0x10, case.entity(other))
            meet(case, boxes, order[0], other)
            if rng.random() < 0.7:  # every handler gets its share
                kind, hurt = rng.choice(rng.choice(handler_kinds(case.symbols["hitHandlerIndex"])))
                case.put(case.entity(other) + 0x3f, kind, 1)
                case.put(case.entity(order[0]) + 0x40, hurt, 1)
    case.hooks["SoundReq"] = sound_request
    if hooked:
        seed = rng.random()
        for name in case.symbols:
            if HANDLER.match(name):
                case.hooks[name] = hit_handler(name, seed)


def check_hit_pairs(case):
    """The pairs of every slot, with hooked hit handlers: which one runs, its arguments, and what happens with its answer."""
    hit_pairs(case, True)


def check_hits(case):
    """The whole check of a frame with the real hit handlers."""
    hit_pairs(case, False)


def entity_touch(case):
    boxes = world(case)
    a, b = case.rng.sample(range(OBJECTS), 2)
    meet(case, boxes, a, b, True)
    case.args = case.entity(a), case.entity(b)


def player_side(case):
    rng = case.rng
    world(case)
    floor, player = case.entity(rng.randrange(PLAYERS, OBJECTS)), case.entity(rng.randrange(PLAYERS))
    for offset, feet in ((0x32, 0), (0x36, 3)):
        at = rng.choice((0x200, 0, 5, 0xfffa, 0x8000, 0x7ffc))
        case.put(floor + offset, at, 2)
        case.put(player + offset, at - feet - near_limit(rng, 8) & 0xffff, 2)
    case.put(floor + 0x60, rng.choice((0, rng.randrange(16), rng.randrange(16), rng.getrandbits(32))))  # a pointer there would hide bits
    case.args = floor, player


def touching_players(case):
    rng = case.rng
    boxes = world(case)
    e = rng.randrange(PLAYERS, OBJECTS)
    meet(case, boxes, e, rng.randrange(PLAYERS), True)
    for i in range(PLAYERS):
        if rng.random() < 0.15:
            case.put(case.symbols["playerWork"] + WORK * i + 0x28, 0)
        if rng.random() < 0.7:
            case.put(case.entity(i) + 0x3a, 0, 2)
    case.args = (case.entity(e),)


def slots_of(case, chance_full):
    world(case, False)
    count = case.rng.choice((1, 1, 2, 4, 8, 15, 15))
    if case.rng.random() < chance_full:
        count = SLOTS
    return [case.entity(20 + i) for i in range(count)]


def add_slot(case):
    ring(case, slots_of(case, 0.15))
    case.args = (case.entity(case.rng.randrange(OBJECTS)),)


def remove_slot(case):
    rng = case.rng
    used = slots_of(case, 0.15)
    ring(case, used)
    for e in used:
        case.put(e + 0x5e, rng.choice((0xff, 0x10, rng.randrange(256), rng.randrange(256) & 0xef)), 1)
    case.args = (rng.choice((used[0], used[min(1, len(used) - 1)], rng.choice(used), rng.choice(used), case.entity(0))),)


def players_on_floor(case):
    rng = case.rng
    boxes = world(case)
    floor = rng.randrange(PLAYERS, OBJECTS)
    e, box = case.entity(floor), boxes[floor]
    place = [rng.choice((0x200, 0x8000, 0xfffe, 2)) for _ in range(2)]
    layer = rng.choice((0x4000, 0x8000, 0xc000)) | rng.getrandbits(14)
    case.put(e + 0x32, place[0], 2)
    case.put(e + 0x36, place[1], 2)
    case.put(e + 0x50, layer, 2)
    case.put(e + 0x60, rng.choice((0, rng.getrandbits(32))))
    for i in range(PLAYERS):
        at, work = case.entity(i), case.symbols["playerWork"] + WORK * i
        distance = [rng.randint(-reach, max(-reach, reach - 1)) for reach in box[2:4]]
        if rng.random() < 0.4:
            axis = rng.randrange(2)
            distance[axis] = near_limit(rng, box[2 + axis])
        case.put(at + 0x32, place[0] + distance[0] & 0xffff, 2)
        case.put(at + 0x36, place[1] + distance[1] - 3 & 0xffff, 2)
        case.put(at + 0x3a, rng.choice((0, 0, -4, -5, -6, -7, 5, 20, rng.randint(-60, 60))) & 0xffff, 2)
        case.put(at + 0x14, rng.choice((1, 1, 1, 2, 3, rng.randrange(20))), 1)
        case.put(at + 0x50, rng.choice((layer & 0xc000, 0xc000, layer & 0xc000, rng.getrandbits(2) << 14)) | rng.getrandbits(14), 2)
        case.put(work + 0x08, rng.choice((0x1ac, 0x1ad, 4, rng.getrandbits(16))), 2)
        case.put(work + 0x36, rng.choice((0, 0x80, 0x80)) | rng.choice((0, 0, 0, 0xffff ^ 0x10d1, 1 << rng.choice((0, 4, 6, 12)), 1 << rng.randrange(16))), 2)
        if rng.random() < 0.1:
            case.put(work + 0x28, 0)
    case.args = (e,)


TESTS = {  # routine: (generator, cases, compare the result)
    "CheckHitPairs": (check_hit_pairs, 400, False),
    "CheckHits": (check_hits, 300, False),
    "_Z16CheckEntityTouchP9OBJ_WORK_S0_": (entity_touch, 600, True),
    "_Z16CheckEntityTouchP9OBJ_WORK_S0_:asm": (entity_touch, 200, ("r1", "r2")),  # r1 and r2 reach a bx at the end of set00_init
    "yukaSetPlayerSide": (player_side, 400, False),
    "_Z21GetTouchingPlayerMaskP9OBJ_WORK_": (touching_players, 400, True),
    "_Z12AddCheckSlotP9OBJ_WORK_": (add_slot, 300, False),
    "_Z12AddCheckSlotP9OBJ_WORK_:asm": (add_slot, 100, ("r3",)),  # r3 reaches a bx after the return of boomerang_init
    "AddCheckSlotFirst": (add_slot, 300, False),
    "RemoveCheckSlot": (remove_slot, 400, False),
    "RemoveCheckSlot:asm": (remove_slot, 200, ("r1", "r2", "r3")),  # the same, after PlCreateItemObjOnce and PlSetWeaponObj
    "CheckPlayersOnFloor": (players_on_floor, 500, False),
    "CheckSmallPlayersOnFloor": (players_on_floor, 500, False),
}
