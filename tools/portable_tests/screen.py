"""Random cases for gba_screen_bg.cpp, gba_screen_draw.cpp and gba_screen_boomerang.cpp."""
import random

OBJECTS = 0x02320000       # free memory for the objects that are drawn
OBJECT_SIZE = 0x90
SPRITES = 0x02310000       # free memory for the sprite data
ACT_TILES = 0x02300000     # free memory for the act tile table
LAYERS = (0x0000, 0x4000, 0x8000, 0xc000)
LISTS = ("data_0212d888", "data_0212db0c", "data_0212d380", "data_0212d604")
OAM_COUNT = 104


# Background

def scroll(case):
    """Scroll position, origin of the map and picture offset; returns the scroll position in the map."""
    rng, state = case.rng, case.symbols["mapState"]
    for axis in (0, 2):
        origin = rng.choice((0, 0, 0x100, rng.randrange(0x400), rng.randrange(0xf000)))
        position = rng.choice((rng.randrange(0x301), rng.randrange(0x301), rng.choice((0, 0xff, 0x100, 0x1f8, 0x1ff, 0x200, 0x207, 0x300, 7, 8))))
        if axis == 2 and origin > 0x40 and rng.random() < 0.1:
            position = -rng.randrange(1, 0x40)  # above the map: reads what is in front of it
        offset = rng.choice((0, 0, 8, 0x10, 0x18, 1, 7, rng.randrange(0x400), -8, -0x10, -rng.randrange(0x200)))
        case.put(state + 0x18 + axis, origin, 2)
        case.put(state + 0x20 + axis, origin + position, 2)
        case.put(state + 0x1c + axis, offset, 2)


def update_bg(case):
    rng = case.rng
    scroll(case)
    index = rng.randrange(2)
    case.put("drawBufferIndex", index, 1)
    for i in range(2):
        case.put(case.symbols["bgScreenPageDirty"] + i, rng.choice((1, 1, 1, 1, 0x80, 0xff, 0)), 1)
    noise = random.Random(rng.random())
    for name in ("data_02140fa0", "data_02148fa0"):  # every entry its own value
        for at in range(-0x800, 0x8000, 32):
            case.put(case.symbols[name] + at, noise.getrandbits(256), 32)


def cell_args(case):
    rng = case.rng
    index = rng.choice((0, 0xfff, rng.randrange(0x1000), rng.randrange(0x1000)))
    layer = rng.choice(LAYERS) | rng.choice((0, 0x3fff, rng.randrange(0x4000)))
    for name in ("bgBuffLayer1", "bgBuffLayer2"):
        base = case.symbols[name]
        for c in (index - 1, index, index + 1):
            if 0 <= c < 0x1000:
                case.put(base + 4 + 2 * c, rng.getrandbits(16), 2)
                case.put(base + 0x2004 + c, rng.getrandbits(8), 1)
                case.put(base + 0x3004 + 2 * c, rng.getrandbits(16), 2)
    return index, layer


def set_cell(case):
    index, layer = cell_args(case)
    case.args = (case.rng.choice((case.rng.getrandbits(8), case.rng.getrandbits(16), case.rng.getrandbits(32))), index, layer)


def get_cell(case):
    case.args = cell_args(case)


def set_cell_kind(case):
    index, layer = cell_args(case)
    kind = case.rng.choice((0, 0x7ff, case.rng.randrange(0x800)))
    for name in ("bgBuffLayer1", "bgBuffLayer2"):
        for table in (0x5004, 0x6004):
            case.put(case.symbols[name] + table + 2 * kind, case.rng.getrandbits(16), 2)
    case.args = (kind, index, layer)


# Objects

def sprites(case, big):
    """Sprite data with something for every spriteIndex and frameIndex, because the mistake with a full OAM reads other fields."""
    rng = case.rng
    frames, at = [], 0x2000
    for _ in range(12):
        count = rng.choice((1, 1, 2, 3, 4, rng.randint(1, 9), rng.randint(5, 60) if big else 2))
        data = bytearray([count])
        for _ in range(count):
            data += bytes((rng.choice((0xf8, 0xf0, 0, rng.getrandbits(8))), rng.choice((0xf8, 0xf0, 0xe0, 0, rng.getrandbits(8))),
                           rng.getrandbits(8), rng.getrandbits(8), rng.choice((0, 0x88, rng.getrandbits(8)))))
        data += bytes(-len(data) % 4)
        for i in range(0, len(data), 4):
            case.put(SPRITES + at + i, int.from_bytes(data[i:i + 4], "little"))
        frames.append(at)
        at += len(data)
        if rng.random() < 0.5:  # odd start, nothing needs it to be aligned
            case.put(SPRITES + at, count, 1)
            case.put(SPRITES + at, 0x01000000 | rng.getrandbits(8) << 8)
            frames.append(at + 3)
            for i in range(4, 12, 4):
                case.put(SPRITES + at + i, rng.getrandbits(32))
            at += 12
    case.put("sselCellBlock", SPRITES)
    for i in range(256):
        case.put(SPRITES + 4 * i, 0x400 + 0x400 * (i % 3))
    for i in range(768):
        case.put(SPRITES + 0x400 + 4 * i, rng.choice(frames))


def ground(case):
    """A map with a few kinds of ground. Returns a function that gives a cell a random one in each layer."""
    rng = case.rng
    tiles = [0x13, 0x23, 0x13, 0x23, 0, 0x12, 0x113, 0x22, 0x33, 0x4013]
    case.put("data_02171e10", ACT_TILES)
    for i, tile in enumerate(tiles):
        case.put(ACT_TILES + 2 * (i + 5), tile, 2)
        for name in ("bgBuffLayer1", "bgBuffLayer2"):
            case.put(case.symbols[name] + 0x5004 + 2 * i, i + 5, 2)
    case.put(case.symbols["bgBuffLayer1"] + 0x5004, rng.randrange(5, 9), 2)  # entry 0, all other cells

    def fill(x, y, origin):
        index = (x - origin[0] & 0x3ff) >> 4 | (y - origin[1] & 0x3ff) >> 4 << 6
        for name in ("bgBuffLayer1", "bgBuffLayer2"):
            case.put(case.symbols[name] + 4 + 2 * index, rng.randrange(len(tiles)), 2)
    return fill


def draw_entities(case):
    rng, symbols = case.rng, case.symbols
    mode = rng.choice(("few", "few", "some", "full", "full", "full", "shadows"))
    sprites(case, mode == "full")
    fill = ground(case)
    state = symbols["mapState"]
    origin = [rng.choice((0, 0x100, rng.getrandbits(16))) for _ in range(2)]
    camera = [(o + rng.choice((0, rng.randrange(0x300), rng.randrange(0x300)))) & 0xffff for o in origin]
    for i in range(2):
        case.put(state + 0x18 + 2 * i, origin[i], 2)
        case.put(state + 0x1c + 2 * i, rng.getrandbits(16), 2)
        case.put(state + 0x20 + 2 * i, camera[i], 2)
    case.put("frameCounter", rng.getrandbits(32))
    buffer = rng.randrange(2)
    case.put("drawBufferIndex", buffer, 1)
    for i in range(2):
        case.put(symbols["oamTransferPending"] + i, rng.choice((0, 2)), 1)
    case.put("data_0212c4ec", rng.getrandbits(32))
    oam = symbols["objAffineSet"] + 0x400 * buffer
    case.put("objOamWritePtr", oam + 0xc0)
    for i in range(0, 0x400, 4):
        case.put(oam + i, rng.getrandbits(32))
    saved = symbols["data_0212ee90"]
    for i in list(range(6)) + [254]:
        for k in range(4):
            case.put(saved + 16 * i + 4 * k, rng.getrandbits(32))

    rows = [rng.randrange(-40, 0x110) for _ in range(rng.choice((1, 3, 20)))]  # few rows: many equal keys
    air = rng.random()
    number = 0

    def add():
        nonlocal number
        at = OBJECTS + OBJECT_SIZE * number
        number += 1
        for i in range(0, OBJECT_SIZE, 4):
            case.put(at + i, rng.getrandbits(32))
        fixed = rng.random() < 0.1  # screen coordinates
        x = rng.randrange(-40, 0x128) + (0 if fixed else camera[0]) & 0xffff
        y = rng.choice(rows) + (0 if fixed else camera[1]) & 0xffff
        offset = rng.choice((0, 2, 2, 5, 8, 0xfe, 0xf8, rng.getrandbits(8)))
        case.put(at + 0x1c, rng.getrandbits(32) & ~3 & ~(0 if rng.random() < 0.2 else 0x3300) | (2 if fixed else 1))
        case.put(at + 0x2e, offset, 1)
        case.put(at + 0x2f, rng.choice((0, 1, 2, 3, rng.getrandbits(8))), 1)
        case.put(at + 0x30, rng.choice((0, rng.getrandbits(16))) | x << 16)
        case.put(at + 0x34, rng.choice((0, 0, 0x8000, rng.getrandbits(16))) | y << 16)
        case.put(at + 0x38, rng.choice((-rng.randrange(1, 60) << 16, -rng.randrange(0x400000), 0x8000, -0x1000000, rng.randrange(0x200000)))
                 if rng.random() < air else 0)
        case.put(at + 0x2c, rng.choice((0, rng.getrandbits(8), rng.getrandbits(16))), 2)
        case.put(at + 0x50, rng.choice(LAYERS) | rng.randrange(4), 2)
        case.put(at + 0x5e, rng.choice((0, 1, 2, 3, rng.getrandbits(8))), 1)
        case.put(at + 0x5f, rng.choice((0,) * 12 + (1, 2, 5, 255)), 1)
        fill(x, y + offset, origin)
        fill(x, y + offset - 256 if offset & 0x80 else y, origin)
        return at

    full_list = mode == "shadows" and rng.random() < 0.3
    for i, name in enumerate(LISTS):
        if mode == "few":
            count = rng.choice((0, 0, 1, 2, 3, 4))
        elif mode == "some":
            count = rng.randrange(14)
        elif mode == "full":
            count = rng.choice((0, 1, 1, 2, 3, rng.randrange(12), rng.randrange(25)))
        else:
            count = (rng.randrange(12), rng.randrange(12), rng.choice((157, 159, 160)) if full_list else rng.randrange(8), rng.choice((0, 2)))[i]
        pool = [add() for _ in range(min(count, 30))]
        entries = pool + [rng.choice(pool) for _ in range(count - len(pool))]
        case.put(symbols[name], count | rng.getrandbits(24) << 8)
        for k, at in enumerate(entries):
            case.put(symbols[name] + 4 + 4 * k, at)
        case.put(symbols[name] + 4 + 4 * count, OBJECTS + OBJECT_SIZE * 200)  # not in the list


# Boomerang

def record(name, arguments, watched, keeps_r0=False, change=None):
    """Stands in for a routine that calls far into the game: remembers its arguments and the objects, and destroys the scratch registers."""
    def run(cpu, seen):
        seen.append((name, tuple(cpu.r[:arguments]), tuple(cpu.read(at, 4) for at in watched)))
        if change:
            change(cpu, len(seen))
        rng = random.Random(len(seen))
        for i in range(1 if keeps_r0 else 0, 4):
            cpu.r[i] = rng.getrandbits(32)
        cpu.r[12] = rng.getrandbits(32)
    return run


def boomerang_objects(case, action=None):
    rng, symbols = case.rng, case.symbols
    e, owner = case.entity(0), case.entity(2)
    number = rng.randrange(4)
    work = symbols["playerWork"] + 0x94 * number
    for at, size in ((e, 0x8c), (owner, 0x8c), (symbols["playerWork"], 4 * 0x94)):
        for i in range(0, size, 4):
            case.put(at + i, rng.getrandbits(32))
    for i in range(4):
        case.put(symbols["playerWork"] + 0x94 * i + 0x28, owner if i == number else case.entity(4))
    case.put("objActionsFrozen", rng.choice((0,) * 9 + (1,)), 1)
    case.put(e + 0x0a, number, 1)
    case.put(e + 0x0b, rng.choice((0, 0, 1, 0x23, rng.getrandbits(8))), 1)
    case.put(e + 0x14, rng.randrange(4) if action is None else action, 1)
    case.put(e + 0x17, rng.choice((0, 1, 12, 13, 30)), 1)
    case.put(e + 0x18, rng.choice((0, 1, 0x10, 0x11, 0x21, 0xf, rng.getrandbits(8))), 1)
    case.put(e + 0x1b, 9, 1)
    case.put(e + 0x24, ACT_TILES + 0x100)
    for i in range(0, 32, 4):
        case.put(ACT_TILES + 0x100 + i, rng.getrandbits(32))
    case.put(e + 0x28, rng.choice((1, 1, 2, 0)), 1)
    case.put(e + 0x2a, rng.randrange(8), 1)
    case.put(e + 0x2b, rng.randrange(32), 1)
    case.put(e + 0x41, rng.choice((0, 0x80)), 1)
    case.put(e + 0x54, owner)
    case.put(owner + 0x14, rng.choice((1, 1, 1, 0x13, 0x13, 0, 2, 0x12, 0x14)), 1)
    case.put(owner + 0x29, rng.choice((1, 0, 2, 3, rng.getrandbits(8))), 1)
    case.put(owner + 0x2a, rng.randrange(8), 1)
    case.put(owner + 0x50, rng.choice(LAYERS) | rng.choice((0, rng.randrange(0x4000))), 2)
    case.put(work + 4, rng.choice((1, 2, 4, 0x11, 0x22, 0x80, 0xf7, 0, 8, 9, 0x88)), 1)
    case.put(work + 0x0d, rng.choice((rng.randrange(32), 0, 0x7f, 0x80, 0xff, 0xff)), 1)
    case.put(work + 0x1a, rng.choice((0,) * 10 + (1, 0x80)), 1)
    case.put(work + 0x1b, rng.choice((0,) * 10 + (1, 0x80)), 1)
    watched = [e + i for i in range(0, 0x8c, 4)] + [work + 0x2c]
    gone = rng.random() < 0.5

    def put_back(cpu, _):
        if gone:
            cpu.write(e + 0x1c, 4, 0)
            cpu.write(e + 0x18, 1, 1)

    def add_slot(cpu, _):  # what it returns with, and a change of the player that boomerang_wait has to see
        if gone:
            cpu.write(work + 4, 1, 1)

    for name, change, keeps in (("RemoveCheckSlot", None, False), ("PutObjWork", put_back, False), ("_Z12AddCheckSlotP9OBJ_WORK_", add_slot, False),
                                ("_Z10EnqueueSFXi", None, False), ("_Z17PlWeaponFireCheckP9OBJ_WORK_", None, False), ("HitCell", None, True),
                                ("_Z10DrawEntityP9OBJ_WORK_", None, True)):
        case.hooks[name] = record(name, 4 if name == "HitCell" else 1, watched, keeps, change)
    case.args = (e,)


def boomerang(case):
    boomerang_objects(case)
    ground(case)


def boomerang_init(case):
    boomerang_objects(case, 0)


def boomerang_wait(case):
    boomerang_objects(case, 1)


TESTS = {  # routine: (generator, cases, compare the result)
    "_Z15UpdateBgScreensv": (update_bg, 80, False),
    "_Z12DrawEntitiesv": (draw_entities, 350, False),
    "SetCollisionData": (set_cell, 300, False),
    "_Z12SetTileIndexltt": (set_cell, 300, False),
    "_Z12GetTileIndextt": (get_cell, 300, True),
    "_Z11SetCellKindmtm": (set_cell_kind, 300, False),
    "Boomerang": (boomerang, 1000, False),
    "boomerang_init": (boomerang_init, 600, False),
    "boomerang_wait": (boomerang_wait, 800, False),
}
