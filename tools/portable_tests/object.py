"""Random cases for gba_object_hit.cpp, gba_object_anim.cpp and gba_object_push.cpp."""
import importlib.util
import random

spec = importlib.util.spec_from_file_location("tests_cell", "tools/portable_tests/cell.py")
cell = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cell)

FREE = 0x02300000
ACT_TILES, BOX, RECORDS, ARCHIVE, TABLE = FREE, FREE + 0x12000, FREE + 0x13000, FREE + 0x14000, FREE + 0x1a000
LAYERS = (0x0000, 0x4000, 0x8000, 0xc000)
WORK = 0x94  # size of PlayerData


def junk(cpu, seed, keep=()):
    rng = random.Random(seed)
    for i in (0, 1, 2, 3, 12):
        if i not in keep:
            cpu.r[i] = rng.getrandbits(32)


def record(name, arguments, entities=(), result=None):
    """Stands in for a routine: remembers its arguments and the entities at that moment, leaves junk in r0 to r3."""
    def run(cpu, seen):
        seen.append((name, tuple(cpu.r[:arguments]), tuple(cpu.read(e + i, 4) for e in entities for i in range(0, 0x80, 4))))
        junk(cpu, len(seen))
        if result is not None:
            cpu.r[0] = result(cpu) if callable(result) else result
    return run


def entity(case, number):
    at = case.entity(number)
    for i in range(0, 0x80, 4):
        case.put(at + i, case.rng.getrandbits(32))
    case.put(at + 0x50, case.rng.choice(LAYERS + (0xc000,)) | case.rng.getrandbits(14), 2)
    return at


def half(case, at, value):
    case.put(at, value & 0xffff, 2)


def limit(rng, reach):
    """A distance around the limits -reach and reach."""
    return rng.choice((0, 1, -1, reach, -reach, reach + 1, -reach - 1, rng.randint(-reach, reach), rng.randint(-reach, reach), rng.randint(-reach, reach),
                       rng.randint(-300, 300)))


def coordinate(rng):
    return rng.choice((rng.randrange(0x400), rng.randrange(0x400), 0, 1, 0xffff, 0x7fff, 0x8000, rng.getrandbits(16)))


def hitbox(case, at, number=0):
    rng, box = case.rng, BOX + 0x10 * number
    values = [rng.choice((0, 0, rng.randint(-10, 10), rng.randint(-128, 127))) for _ in range(2)]
    values += [rng.choice((0, 1, rng.randint(1, 16), rng.randint(1, 16), rng.randrange(256))) for _ in range(6)]
    for i, value in enumerate(values):
        case.put(box + i, value & 0xff, 1)
    case.put(at + 0x48, box)
    return values


# Overlap and directions

def pair(case, boxed=False, size=None):
    rng = case.rng
    a, b = entity(case, 0), entity(case, 1)
    box = hitbox(case, b)
    size = size or [rng.choice((0, 1, 8, 0x20, 0xff, rng.randrange(40))) for _ in range(2)]
    flip = rng.getrandbits(1)
    case.put(b + 0x1c, rng.getrandbits(8) & ~4 | flip << 2, 1)
    at = [coordinate(rng), coordinate(rng)]
    reach = [size[i] + (box[6 + i] if boxed else 0) for i in range(2)]
    middle = [0, 0]
    if boxed:
        middle = [-box[0] if flip else box[0], box[1]]
    distance = [limit(rng, r) for r in reach]
    if rng.random() < 0.3:  # one axis wins
        distance[rng.randrange(2)] = 0
    for i, offset in enumerate((0x32, 0x36)):
        half(case, b + offset, at[i])
        half(case, a + offset, at[i] + middle[i] + distance[i])
    # mostly looking there
    dx, dy = -distance[0], -distance[1]
    side = (1 if dx > 0 else 3) if abs(dx) > abs(dy) else (2 if dy > 0 else 0)
    case.put(a + 0x2a, rng.choice((side * 2, side * 2 + 1, side * 2, rng.randrange(8), rng.randrange(256))), 1)
    if rng.random() < 0.8:
        layer = rng.choice(LAYERS[1:])
        case.put(a + 0x50, layer | rng.getrandbits(14), 2)
        case.put(b + 0x50, rng.choice((layer, 0xc000)) | rng.getrandbits(14), 2)
    case.args = (a, b, size[0], size[1])


REACH = [(5, 15), (15, 5), (5, 15), (15, 5)]  # plCarryReach: up, right, down, left


def object_in_reach(case):
    """For PlIsObjectInReach: hitboxes of any size and place, at the limits of the reach of one side."""
    rng = case.rng
    facing = rng.randrange(4)
    pair(case, True, REACH[facing])
    a, b = case.args[:2]
    if rng.random() < 0.7:
        case.put(a + 0x2a, facing * 2 + rng.getrandbits(1), 1)
    case.args = (rng.getrandbits(32), a, b)


def direction_to(case):
    """As the C++ callers do it, with the sign. Nearly equal ratios to 1/8, 3/8, 5/8, 7/8."""
    rng = case.rng
    x, y = (rng.choice((rng.randrange(0x400), rng.randint(-0x8000, 0x7fff), 0)) for _ in range(2))
    long = rng.choice((8 * rng.randrange(40), rng.randrange(300), rng.randrange(0x9000)))
    short = long * rng.choice((1, 3, 5, 7, 0, 8)) // 8 + rng.choice((0, 0, -1, 1))
    if rng.random() < 0.5:
        short = rng.randrange(long + 1)
    d = [long, short] if rng.random() < 0.5 else [short, long]
    d = [v * rng.choice((1, -1)) for v in d]
    sign = lambda v: ((v + 0x8000 & 0xffff) - 0x8000) & 0xffffffff
    case.args = (sign(x), sign(y), sign(x + d[0]), sign(y + d[1]))


def direction_to_wide(case):
    """HitTestPair gives two differences that are not cut to 16 bits."""
    rng = case.rng
    direction_to(case)
    case.args = tuple(rng.choice((v, v, v & 0xffff, rng.choice((0xffff, 0x10000, 0x10020, 0x8000, 0xffff7fff)), rng.getrandbits(18))) for v in case.args)


def direction_entity(case):
    direction_to(case)
    a, b = entity(case, 0), entity(case, 1)
    for at, offset, value in zip((a, a, b, b), (0x32, 0x36, 0x32, 0x36), case.args):
        half(case, at + offset, value)
    case.args = (a, b)


def angle(case):
    rng = case.rng
    tangents = [3, 9, 0x10, 0x5f, 0x66, 0x6e, 0xfa, 0x106, 0x255, 0x280, 0x75d, 0x1b26, 0x517c]
    dx = rng.choice((0, 1, 1, 2, 3, rng.randrange(1, 300), rng.randrange(1, 0x8000)))
    dy = rng.choice((0, rng.randrange(300), rng.randrange(0x8000), min(0x7fff, (dx * rng.choice(tangents) >> 8) + rng.choice((0, 1)))))
    if dx == 1 and rng.random() < 0.5:
        dy = rng.randint(78, 86)
    if rng.random() < 0.02:
        dx = 0x8000
    dx, dy = rng.choice((dx, -dx)), rng.choice((dy, -dy))
    if -0x8000 <= dx < 0 and dy < 0 and (-dy << 8) // -dx >= 0x517c:
        dy = -dy  # nearly straight up, a bit to the left: the original gives 0x100, the C++ 0 (gba_object_anim.cpp)
    case.args = (dx & 0xffffffff, dy & 0xffffffff)


def turn(case):
    rng, at = case.rng, entity(case, 0)
    direction = rng.choice((rng.randrange(32), rng.randrange(32), rng.randrange(256)))
    case.put(at + 0x2b, direction, 1)
    case.args = (at, rng.choice((rng.randrange(32), direction + rng.choice((0, 1, -1, 15, 16, 17, 32)) & 0xff, direction ^ 16, rng.randrange(256))))


def reflect(case):
    rng, at = case.rng, entity(case, 0)
    case.put(at + 0x2b, rng.choice((rng.randrange(32), rng.randrange(256))), 1)
    case.args = (at, rng.choice((0, 0x1111, 1 << rng.randrange(16), rng.getrandbits(16), rng.getrandbits(16) & 0x00ff, rng.getrandbits(16) & 0xff00)))


# Screen, draw lists and sounds

LISTS = ("data_0212d888", "data_0212db0c", "data_0212d380", "data_0212d604")


def view(case, at):
    """The object at the edges of the window of CheckPosOnScreen."""
    rng, state = case.rng, case.symbols["mapState"]
    for scroll, offset, size in ((state + 0x20, 0x32, 0x181), (state + 0x22, 0x36, 0x121)):
        origin = rng.choice((0, rng.randrange(0x400), rng.getrandbits(16)))
        half(case, scroll, origin)
        place = rng.choice((rng.randrange(size), rng.randrange(size), rng.randrange(size), 0, -1, size - 1, size, rng.getrandbits(16)))
        half(case, at + offset, origin + place - 0x40)
    half(case, at + 0x3a, rng.choice((0, 0, rng.randint(-40, 5), rng.randint(-0x140, 0x140), 0x120 - place, 0x121 - place, -place, -place - 1)))


def on_screen(case):
    at = entity(case, 0)
    view(case, at)
    case.args = (at,)


def sounds(case, full=False):
    rng = case.rng
    count = rng.choice((0, 1, 7, 8, 8, 9, rng.randrange(256))) if full else rng.choice((0, 0, 1, 2, 8, rng.randrange(9)))
    case.put("data_021348dc", count, 1)
    for i in range(8):
        case.put(case.symbols["data_02134944"] + 2 * i, rng.getrandbits(16), 2)


def enqueue(case):
    sounds(case, True)
    case.args = (case.rng.getrandbits(32),)


def clipped(case):
    on_screen(case)
    case.hooks["PlSoundReq"] = record("sound", 2)
    case.args += (case.rng.getrandbits(32),)


def enqueue_kept(case):
    sounds(case, True)
    case.args = (case.rng.getrandbits(32), case.rng.getrandbits(32), case.rng.getrandbits(32))


def clipped_kept(case):
    clipped(case)
    case.args = (case.args[0], case.rng.getrandbits(32), case.args[1])


def draw(case):
    rng, at = case.rng, entity(case, 0)
    if rng.random() < 0.8:
        view(case, at)
    case.put(at + 0x08, rng.choice((1, 1, 1, rng.randrange(8))), 1)
    kind = rng.randrange(4)
    case.put(at + 0x0a, kind, 1)
    case.put(at + 0x1c, rng.getrandbits(8) & 0xfc | rng.choice((0, 1, 1, 1, 2, 3)), 1)
    case.put(at + 0x1f, rng.getrandbits(8) & 0xfe | rng.choice((0, 0, 1)), 1)
    case.put(at + 0x21, rng.choice((0xff, 0xfe, 0, rng.randrange(256), rng.randrange(256))), 1)
    case.put("localPlayerIndex", rng.choice((kind, kind, kind ^ 1)), 1)
    case.put(case.symbols["frameState"] + 4, rng.choice((0, 0, 1, 0x80)), 1)
    case.put(case.symbols["frameState"] + 5, rng.choice((0, 0, 0, 1, 0x80)), 1)
    for name in LISTS:
        case.put(name, rng.choice((0, 1, 158, 159, 160, 255, rng.randrange(160))), 1)
    sounds(case)
    case.hooks["PlSoundReq"] = record("sound", 2, (at,))
    case.args = (at,)


# Walls and cells

class World:
    def __init__(self, case, flip=True):
        self.flip = flip
        self.case, self.rng = case, case.rng
        rng = case.rng
        self.origin = tuple(rng.choice((0, 0, 0x100, rng.randrange(0x400), rng.getrandbits(16))) for _ in range(2))
        half(case, case.symbols["mapState"] + 0x18, self.origin[0])
        half(case, case.symbols["mapState"] + 0x1a, self.origin[1])
        case.put("data_02171e10", ACT_TILES)
        self.cells = set()
        self.at = entity(case, 0)
        self.place = [o + rng.choice((rng.randrange(0x400), rng.randrange(64) * 16 + rng.choice((0, 7, 8, 15)))) & 0xffff for o in self.origin]
        half(case, self.at + 0x32, self.place[0])
        half(case, self.at + 0x36, self.place[1])
        self.box = hitbox(case, self.at)
        case.args = (self.at,)

    def fill(self, cell, values, kinds=(0,)):
        cell &= 0xfff
        if cell in self.cells:
            return
        self.cells.add(cell)
        for name in ("bgBuffLayer1", "bgBuffLayer2"):
            base, rng = self.case.symbols[name], self.rng
            self.case.put(base + 0x2004 + cell, rng.choice(values), 1)
            entry = rng.choice((rng.randrange(0x800), rng.randrange(0x800), rng.randrange(0x800), rng.randrange(0x4000, 0x8000)))
            self.case.put(base + 4 + 2 * cell, entry | (rng.choice((0, 0x8000)) if self.flip or entry < 0x800 else 0), 2)
            if entry < 0x800:
                self.case.put(base + 0x5004 + 2 * entry, rng.choice(kinds), 2)

    def cell(self, x, y):
        return (x >> 4 & 0x3f) | (y >> 4 & 0x3f) << 6

    def offset(self, dx, dy):
        return self.cell(self.place[0] - self.origin[0] + dx, self.place[1] - self.origin[1] + dy)


CELLS = (0, 0, 1, 2, 4, 8, 15, 3, 5, 10, 14) + tuple(range(0x10, 0x27)) + (0xff,)


def point_blocked(case):
    """CheckPointBlocked with both tables. Cells up to 0x26, higher ones read behind the tables."""
    rng, w = case.rng, World(case)
    x, y = coordinate(rng), coordinate(rng)
    w.fill(w.cell(x, y), CELLS)
    w.fill(w.cell(x - w.origin[0], y - w.origin[1]), CELLS)
    case.args = (w.at, rng.choice(("projectileMoveCheckTable", "pot_moveCheckTable")), x, y)
    case.put(TABLE, 0)  # the tables are at other addresses in the portable build
    table = case.args[1]
    case.args = (w.at, TABLE, x, y)
    values = [0xfec8, 0xf731, 0x8cef, 0x137f, 0xffff, 0xffff, 0xffff, 0, 0, 0, 0, 0, 0, 0xffff, 0x3333, 0xcccc] + [0] * 6 + [0xffff]
    for i, v in enumerate(values):
        half(case, TABLE + 2 * i, v if rng.random() < 0.5 else rng.getrandbits(16))


def flying(case):
    rng, w = case.rng, World(case)
    b = w.box
    solid = rng.choice((0.2, 0.5, 0.8))
    for dx in {0, b[2], -b[2], b[4], -b[4]}:
        for dy in {0, b[3], -b[3], b[5], -b[5]}:
            w.fill(w.offset(b[0] + dx, b[1] + dy), (0xff,) if rng.random() < solid else (0, 0xfe, 0x0f, 0x10, 0x7f))
    case.args = (w.at, rng.choice((rng.randrange(32), rng.randrange(32), rng.choice((0, 8, 16, 24)), rng.randrange(256))))


def snap(case):
    at = entity(case, 0)
    case.args = (at, case.rng.getrandbits(32))


TILES = (0, 1, 2, 2, 3, 3, 4, 0x13, 0x14, 0x15, 0x20, 0x21, 0x21, 0x22, 0x43, 0x43, 0x44, 0x47, 0x48, 0x48, 0x49, 0x49, 0x4a, 0x4002, 0x4043, 0xffff)


def on_tile(case, dx=0, dy=0):
    rng, w = case.rng, World(case)
    w.fill(w.offset(dx, dy), (0,), (rng.randrange(0x4000), rng.randrange(0x4000), rng.randrange(0x4000), rng.choice((0x4000, 0x4043, 0x4014, 0x7fff)), rng.getrandbits(16)))
    return w


def layer_tile(case):
    """The act tile below the object, by a hook: the lookup itself has its tests."""
    at = entity(case, 0)
    case.args = (at,)
    result = case.rng.choice(TILES + (case.rng.getrandbits(16),))
    for name, register in (("_Z18GetActTileAtEntityP9OBJ_WORK_", 0), ("GetActTileAtEntityR1", 1)):
        def run(cpu, seen, register=register):
            keep = cpu.r[0]
            junk(cpu, 1)
            cpu.r[0] = keep
            cpu.r[register] = result
        case.hooks[name] = run


def plain(case):
    case.args = (entity(case, 0),)


def facing_cell(case):
    """The direct kinds come without the flip bit, see GetCellKindAhead in the C++."""
    w = World(case, flip=False)
    for dx in (-16, 0, 16):
        for dy in (-16, 0, 16):
            w.fill(w.offset(dx, dy), (0,), tuple(case.rng.getrandbits(16) for _ in range(3)))
    case.put(w.at + 0x2a, case.rng.choice((case.rng.randrange(8), case.rng.randrange(8), case.rng.randrange(256))), 1)


def ahead(case, scale=1):
    rng, w = case.rng, World(case, flip=False)
    cell = rng.choice((0, 63, 64, 0xfc0, 0xfff, rng.randrange(0x1000), rng.randrange(0x1000)))
    for d in (-65, -64, -63, -1, 0, 1, 63, 64, 65):
        w.fill(cell + d, (0,), tuple(rng.getrandbits(16) for _ in range(3)))
    case.args = (w.at, rng.choice((rng.randrange(8), rng.randrange(8), rng.randrange(256))), cell * 2)


def hazard(case, hook=False):
    rng, w = case.rng, World(case)
    at = w.at
    for i in range(0x18):
        case.put(ACT_TILES + 2 * i, rng.choice(TILES), 2)
    w.fill(w.offset(w.box[0], w.box[1]), (0,), tuple(range(0x18)) * 3 + (0x4000, 0x4014, 0x4043, 0x7fff, 0x8000))
    case.put(at + 0x14, rng.choice((0, 1, 1, 1, 2, 255)), 1)
    half(case, at + 0x3a, rng.choice((0, 0, 0, 0, 1, -1, 0x8000, rng.getrandbits(16))))
    return w


def fall(case, at=None):
    """The effects, without the hazard test."""
    rng = case.rng
    if at is None:
        at = entity(case, 0)
        hitbox(case, at)
        case.args = (at,)
    effect = entity(case, 1)
    case.put(at + 8, rng.choice((3, 3, 3, 2, rng.randrange(256))), 1)
    case.put(at + 0x60, rng.choice((0, case.entity(2), case.entity(2), case.entity(2))))
    case.put(at + 0x68, rng.choice((0, 0, 1, 0x80, rng.randrange(256))), 1)
    case.hooks["GetSetWork"] = record("set", 3, (at,), rng.choice((0, effect, effect, effect)))
    case.hooks["PutObjWork"] = record("put", 1, (at, effect))


def handle_hazard(case):
    w = hazard(case)
    fall(case, w.at)


# Affine slots and animation

def affine(case):
    rng, at = case.rng, entity(case, 0)
    case.put("affineSlotUsedMask", rng.choice((0, 0xffffffff, rng.getrandbits(32), 0xffffffff ^ 1 << rng.randrange(32), 0xffffffff << rng.randrange(32) & 0xffffffff)))
    case.args = (at,)


def animated(case):
    rng, at = case.rng, entity(case, 0)
    for anim in range(4):
        base = RECORDS + 0x40 * anim
        case.put(TABLE + 4 * anim, base)
        for i in range(8):
            case.put(base + 4 * i, rng.choice((0, 1, 2, 3, 0xff, rng.randrange(40))), 1)
            case.put(base + 4 * i + 1, rng.choice((0, 1, 2, 3, 4, 5, rng.randrange(256))), 1)
            case.put(base + 4 * i + 2, rng.getrandbits(8), 1)
            case.put(base + 4 * i + 3, rng.choice((rng.randrange(128), 0x80, rng.randrange(256))), 1)
    jump = RECORDS + 0x100  # a record that goes back or ahead
    case.put(jump, rng.getrandbits(24) | rng.choice((0x80, 0xff, 0, 0x7f)) << 24)
    half(case, jump + 4, rng.choice((4, 8, 0x40, -4, 2, 0, rng.randint(-0x8000, 0x7fff))))
    case.put(at + 0x24, rng.choice((jump, RECORDS + 4 * rng.randrange(24))))
    case.put(at + 0x28, rng.choice((1, 1, 1, 2, 3, 4, 5, 0, 255)), 1)
    sprite = rng.choice((1, 2, 3, 4))
    case.put(at + 0x1b, sprite, 1)
    frame = rng.choice((0, 1, 2, 3, 0xff, rng.randrange(40)))
    case.put(at + 0x21, frame, 1)
    case.put(at + 0x22, rng.choice((frame, frame, 0, 1, 0xff)), 1)
    half(case, case.symbols["gameState"] + 0x8e, 0)
    case.put(case.symbols["gameState"] + 0x8e, rng.randrange(12), 1)
    case.put("zeldaData", ARCHIVE)
    for entry in (0x93, 0x94, 0x95, 0xa5, 0x280, 0x281, 0x282, 0x288, 0x289, 0x28a):
        case.put(ARCHIVE + 8 * entry, rng.randrange(0x100000) * 4)
        case.put(ARCHIVE + 8 * entry + 4, rng.getrandbits(32))
    for name in ("plGfxFrames0", "plGfxFrames1", "plGfxFrames2", "set42_gfxFrames"):
        for i in range(0x28 if "pl" in name else 4):
            if rng.random() < 0.2:
                case.put(case.symbols[name] + 4 * i, 0, 2)
    case.hooks["_Z8QueueDmamPvt"] = lambda cpu, seen: (seen.append(("dma", cpu.r[0], cpu.r[1], cpu.r[2] & 0xffff)), junk(cpu, 5))
    return at


def animation(case):
    case.args = (animated(case),)


def load(case):
    """Graphics set 3 has frames 0 to 3 only."""
    rng, at = case.rng, animated(case)
    case.args = (at, rng.randrange(4))


def start(case, load=True):
    rng, at = case.rng, animated(case)
    # With the real table: the animations of the players, or the first two of an enemy
    sprite = rng.choice((1, 2, 3, 4))
    case.put(at + 0x1b, sprite, 1)
    case.args = (at, rng.randrange(20 if sprite < 3 else 2)) + ((rng.randrange(4),) if load else ())


def start_only(case):
    start(case, False)


# Gravity

def gravity(case):
    rng, at = case.rng, entity(case, 0)
    g = rng.choice((0x2000, 0x1000, 0, rng.randrange(0x8000), -0x100))
    z = rng.choice((0, 0, -1, -rng.randrange(0x40000), rng.randint(-0x400000, 0x10000)))
    velocity = rng.choice((0, z, z - 1, z + 1, rng.randint(-0x40000, 0x40000), g - 0x133334 // 10 * rng.randrange(3), g - rng.randint(0x13300, 0x13380), rng.getrandbits(32)))
    case.put(at + 0x38, z & 0xffffffff)
    case.put(at + 0x10, velocity & 0xffffffff)
    case.args = (at, g & 0xffffffff)


# Players

def fill_players(case, count=4):
    rng, out = case.rng, []
    for i in range(4):
        at, work = entity(case, 1 + i), case.symbols["playerWork"] + WORK * i
        for k in range(0, 0x3c, 4):
            case.put(work + k, rng.getrandbits(32))
        case.put(at + 0x0a, i, 1)
        case.put(at + 0x14, rng.choice((1, 2, 2, 3, 5, 0xb, 0x10, 4, rng.randrange(21))), 1)
        case.put(at + 0x29, rng.choice((0, 0, 1, 2, 0x80)), 1)
        case.put(work + 5, rng.choice((0, 0, 1, 2, 2, 3)), 1)
        case.put(work + 0x36, rng.choice((0, 0, 0, 0xe5ae, 1 << rng.randrange(16), 1 << rng.randrange(16), rng.getrandbits(16))), 2)
        case.put(work + 0x3c, rng.choice((0, 0, 0, 1, 0x80)), 1)
        case.put(work + 0x8b, rng.choice((0, 0x80, 0x0f, 0x70, 0x10, 0x8f, rng.randrange(256))), 1)
        case.put(work + 0x28, at if i == 0 or rng.random() < 0.9 else 0)
        case.put(case.symbols["playerKeysPrev"] + 2 * i, rng.choice((0, 0, 0xefff, 0x1000, rng.getrandbits(16))), 2)
        out.append(at)
    return out


def one_player(case):
    case.args = (case.rng.choice(fill_players(case)),)


def one_player_or_none(case):
    one_player(case)
    if case.rng.random() < 0.05:
        case.args = (0,)


def free_map(case):
    """No walls, so that LinearMoveDirection moves. Some cells are solid."""
    for name in ("bgBuffLayer1", "bgBuffLayer2"):
        for i in range(0, 0x1000, 4):
            case.put(case.symbols[name] + 0x2004 + i, 0)


def near_target(case, e, box, target, number):
    rng = case.rng
    other = hitbox(case, target, number)
    distance = [limit(rng, box[6 + i] + other[6 + i]) for i in range(2)]
    if rng.random() < 0.3:
        distance[1] = distance[0]
    place = [v + rng.choice((0, 0, 1, -1)) for v in distance]
    for i, offset in enumerate((0x32, 0x36)):
        half(case, target + offset, e[i] + box[i] - other[i] + place[i])


def push_hook(case, targets):
    def run(cpu, seen):
        seen.append(("move", cpu.r[0], cpu.r[1], cpu.r[2] & 0xff, tuple(cpu.read(t + 0x15, 1) for t in targets)))
        junk(cpu, len(seen))
    case.hooks["_Z19LinearMoveDirectionP9OBJ_WORK_lh"] = run


def push(case):
    rng, at = case.rng, entity(case, 0)
    box = hitbox(case, at)
    place = [coordinate(rng), coordinate(rng)]
    half(case, at + 0x32, place[0])
    half(case, at + 0x36, place[1])
    players = fill_players(case)
    for i, p in enumerate(players):
        near_target(case, place, box, p, 1 + i)
    push_hook(case, players)
    case.args = (at,)
    return at, players


def push_one(case):
    at, players = push(case)
    case.args = (at, players[0])


def interact(case, take=False):
    rng, at = case.rng, entity(case, 0)
    count = rng.choice((0, 1, 2, 63, 64, rng.randrange(65), rng.randrange(8)))
    for i in range(64):
        value = (at if rng.random() < 0.2 else rng.choice((case.entity(1), case.entity(2), case.entity(3)))) if i < count else 0
        if not take and rng.random() < 0.02:
            value = 0
        case.put(case.symbols["plScratchBuffer"] + 4 * i, value)
    case.put("data_0212c968", at)  # behind the list
    case.args = (at,)


def interact_take(case):
    interact(case, True)


FLAG = ("r1", "r2", "r3")
TESTS = {  # routine: (generator, cases, compare the result; for ":asm" the registers to leave out)
    "CheckOverlapFacing": (pair, 1000, True),
    "CheckEntityOverlap": (pair, 800, True),
    "TestOverlapFacing:asm": (pair, 800, ()),
    "gba_L_02089540:asm": (object_in_reach, 2000, ("r1", "r2", "r3")),
    "TestEntityOverlap:asm": (pair, 800, ("r3",)),  # r3: gba_L_0208975c sets it again for every object
    # r1 to r3: only PlNormal reads r1 afterwards, and it is C++ now (gba_object_player.cpp, walk)
    "EnqueueSFXKeepEntity:asm": (enqueue_kept, 300, ("r1", "r2", "r3")),
    "gba_L_02085654:asm": (clipped_kept, 200, ("r1", "r2", "r3")),
    "_Z20CalculateDirectionTossss": (direction_to, 1500, True),
    "_Z20CalculateDirectionTossss:asm": (direction_to_wide, 800, ()),
    "_Z26CalculateDirectionToEntityP9OBJ_WORK_S0_": (direction_entity, 400, True),
    "_Z14CalculateAngless": (angle, 1500, True),
    "_Z19TurnDirectionTowardP9OBJ_WORK_i": (turn, 800, False),
    "_Z16ReflectDirectionP9OBJ_WORK_t": (reflect, 600, False),
    "_Z16ReflectDirectionP9OBJ_WORK_t:asm": (reflect, 200, ("r2",)),
    "CheckPosOnScreen": (on_screen, 800, True),
    "_Z10EnqueueSFXi": (enqueue, 300, False),
    "_Z15SoundReqClippedP9OBJ_WORK_m": (clipped, 300, False),
    "_Z10DrawEntityP9OBJ_WORK_": (draw, 1500, False),
    "_Z17CheckPointBlockedP9OBJ_WORK_PKttt": (point_blocked, 1200, True),
    "UpdateWallFlagsFlying:asm": (flying, 1200, ("r0",)),  # ":asm" because the original changes r4 to r7. Its callers are C++ now
    "SnapToCellCenter": (snap, 200, False),
    "SnapToCellCenter:asm": (snap, 200, ("r3",)),
    "UpdateProjectileLayer": (layer_tile, 400, False),
    "gba_L_020861ac": (plain, 100, False),
    "gba_L_020861ac:asm": (plain, 100, ()),
    "GetEntityCellAndFacing:asm": (facing_cell, 400, ()),
    "GetCellKindAhead:asm": (ahead, 800, ()),
    "GetTileHazardType": (hazard, 1500, True),
    "func_02085bc4": (fall, 300, False),
    "gba_L_02085bc8": (fall, 100, False),
    "gba_L_02085bcc": (fall, 100, False),
    "_Z16HandleTileHazardP9OBJ_WORK_": (handle_hazard, 800, True),
    "_Z16HandleTileHazardP9OBJ_WORK_:asm": (handle_hazard, 300, FLAG),
    "_Z15AllocAffineSlotP9OBJ_WORK_": (affine, 500, False),
    "_Z14FreeAffineSlotP9OBJ_WORK_": (affine, 500, False),
    "_Z26UpdateAnimationSingleFrameP9OBJ_WORK_": (animation, 800, False),
    "_Z26UpdateAnimationSingleFrameP9OBJ_WORK_:asm": (animation, 200, FLAG),
    "_Z25UpdateAnimationFourFramesP9OBJ_WORK_": (animation, 800, False),
    "_Z22UpdateAnimationLoadGfxP9OBJ_WORK_h": (load, 1500, False),
    "_Z22UpdateAnimationLoadGfxP9OBJ_WORK_h:asm": (load, 300, FLAG),
    "_Z20InitAnimationLoadGfxP9OBJ_WORK_hh": (start, 800, False),
    "_Z20InitAnimationLoadGfxP9OBJ_WORK_hh:asm": (start, 300, FLAG),
    "_Z24InitAnimationForceUpdateP9OBJ_WORK_h": (start_only, 400, False),
    "_Z13UpdateGravityP9OBJ_WORK_i": (gravity, 500, True),
    "_Z13GravityUpdateP9OBJ_WORK_i": (gravity, 1000, True),
    "_Z13GravityUpdateP9OBJ_WORK_i:asm": (gravity, 300, FLAG),
    "_Z12PlCanBeMovedP9OBJ_WORK_": (one_player, 800, True),
    "PlCanRidePlatform": (one_player_or_none, 800, True),
    "_Z13PushOutEntityP9OBJ_WORK_S0_": (push_one, 1500, True),
    "_Z14PushOutPlayersP9OBJ_WORK_": (push, 800, False),
    "PushOutPlayersStrict": (push, 1000, True),
    "RegisterInteractEntity": (interact, 200, False),
    "UnregisterInteractEntity": (interact_take, 200, False),
}
