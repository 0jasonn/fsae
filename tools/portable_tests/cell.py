"""Random cases for gba_cell.cpp and gba_cell_boomerang.cpp."""
import random

ACT_TILES = 0x02300000  # free memory for the act tile table
LAYERS = (0x0000, 0x4000, 0x8000, 0xc000)
FLY_OVER = (269, 270, 213, 214, 1186)  # projectilePassCells
KINDS = (0, 1, 2, 0x43, 0x176, 0x3fff) + FLY_OVER
HIT_KINDS = (213, 215, 224, 38, 178, 185, 196, 145, 152, 159, 166, 173, 231, 1312)  # some of hitCellKinds
TILES = (0, 1, 2, 3, 0x14, 0x21, 0x43, 0x44, 0x46, 0x47, 0x48, 0x49, 0x4009, 0x4047, 0xffff)


def signed(value):
    return value - 0x10000 if value & 0x8000 else value


class Map:
    """Both layer maps around some world positions, with values that are mostly different from cell to cell."""

    def __init__(self, case):
        self.case, self.rng = case, case.rng
        rng = case.rng
        self.origin = tuple(rng.choice((0, 0, 0x100, rng.randrange(0x400), rng.getrandbits(16))) for _ in range(2))
        case.put(case.symbols["mapState"] + 0x18, self.origin[0], 2)
        case.put(case.symbols["mapState"] + 0x1a, self.origin[1], 2)
        case.put("data_02171e10", ACT_TILES)
        for kind in KINDS:
            case.put(ACT_TILES + 2 * kind, rng.choice(TILES + (rng.getrandbits(16),)), 2)
        self.cells = set()

    def position(self, near_edge=True):
        """A world position, often at the edge of a cell or of the map."""
        rng, out = self.rng, []
        for origin in self.origin:
            out.append(origin + rng.choice((rng.randrange(0x400), rng.randrange(64) * 16 + rng.choice((0, 15, 1, 14)),
                                            rng.choice((-1, -16, -17, 0, 0x3ff, 0x400, 0x3f0))) if near_edge else (rng.randrange(0x20, 0x3e0),)) & 0xffff)
        return out

    def cell(self, x, y):
        return (x - self.origin[0] & 0x3ff) >> 4 | (y - self.origin[1] & 0x3ff) >> 4 << 6

    def fill_cell(self, cell):
        if cell in self.cells or not 0 <= cell < 0x1000:
            return
        self.cells.add(cell)
        rng, case = self.rng, self.case
        for name in ("bgBuffLayer1", "bgBuffLayer2"):
            base = case.symbols[name]
            entry = rng.choice((rng.randrange(0x800), rng.randrange(0x800), rng.choice((0, 0x7ff, 0x3fff, 0x4000, 0x7fff)), 0x4000 | rng.randrange(0x4000)))
            kind = rng.choice(KINDS + KINDS + (0x4000, 0xffff, 0x4123))
            if entry & 0x3fff < 0x800 and not entry & 0x4000:
                case.put(base + 0x5004 + 2 * entry, kind, 2)
                case.put(ACT_TILES + 2 * (kind & 0x3fff), rng.choice(TILES + (rng.getrandbits(16),)), 2)
            case.put(base + 4 + 2 * cell, entry | rng.choice((0, 0x8000)), 2)
            case.put(base + 0x2004 + cell, rng.choice((0, 0, 1, 2, 4, 8, 15, 0xf, 0x10, 0x18, 0xff, rng.randrange(0x3c))), 1)
            case.put(base + 0x3004 + 2 * cell, rng.getrandbits(16), 2)  # screenSave, must not be read

    def fill(self, x, y):
        """The cell of a position, its neighbours, and the cell with x and y swapped."""
        for dx in (-16, 0, 16):
            for dy in (-16, 0, 16):
                self.fill_cell(self.cell(x + dx, y + dy))

    def entity(self, near_edge=True):
        case, rng = self.case, self.rng
        at = case.entity(0)
        for i in range(0, 0x80, 4):
            case.put(at + i, rng.getrandbits(32))
        x, y = self.position(near_edge)
        case.put(at + 0x32, x, 2)
        case.put(at + 0x36, y, 2)
        case.put(at + 0x50, rng.choice(LAYERS) | rng.choice((0, 0x3fff, rng.randrange(0x4000))), 2)
        return at, x, y


def offset(rng):
    return rng.choice((0, 3, -4, 8, -8, rng.randint(-40, 40), rng.randint(-0x500, 0x500)))


def by_cell(case):
    m = Map(case)
    cell = case.rng.choice((0, 0xfff, 0x800, case.rng.randrange(0x1000)))
    m.fill_cell(cell)
    m.fill_cell(cell + 1)
    m.fill_cell(cell - 1)
    case.args = (cell, case.rng.choice(LAYERS) | case.rng.choice((0, 0x3fff, case.rng.randrange(0x4000))))


def by_position(case):
    m = Map(case)
    x, y = m.position()
    m.fill(x, y)
    case.args = (x, y, case.rng.choice(LAYERS) | case.rng.choice((0, 0x3fff, case.rng.randrange(0x4000))))


def by_position_signed(case):
    by_position(case)
    x, y, layer = case.args
    case.args = (signed(x), signed(y), layer)


def by_entity(case):
    m = Map(case)
    at, x, y = m.entity()
    m.fill(x, y)
    case.args = (at,)


def by_entity_offset(case):
    m = Map(case)
    at, x, y = m.entity()
    dx, dy = offset(case.rng), offset(case.rng)
    m.fill(x + dx, y + dy)
    m.fill(x, y)
    case.args = (at, dx, dy)


def by_cell_r1(case):
    """GetCollisionDataR1: cell in r1, layer in r3. Its caller makes 16-bit values of both."""
    by_cell(case)
    cell, layer = case.args
    case.args = (case.entity(3), cell)
    case.registers = {3: layer}


def act_tile_for_kind(case):
    m = Map(case)
    rng = case.rng
    case.args = (rng.choice(KINDS + (0x4000, 0x7fff, 0x8001, 0xbfff, 0xffff, 0x4009)),)
    case.put(ACT_TILES + 2 * (case.args[0] & 0xffff), rng.getrandbits(16), 2)


def kind_for_tile(case):
    Map(case)
    rng = case.rng
    tile = rng.choice((0, 0x7ff, 0x3fff, 0x4000, 0x4001, 0x7fff, 0x8000, 0xffff, rng.getrandbits(16), rng.randrange(0x800)))
    for name in ("bgBuffLayer1", "bgBuffLayer2"):
        case.put(case.symbols[name] + 0x5004 + 2 * tile, rng.getrandbits(16), 2)
    case.args = (tile, rng.choice(LAYERS) | rng.randrange(0x4000))


def projectile_layer(case):
    """UpdateProjectileLayer, an assembly caller of GetActTileAtEntityR1."""
    by_entity(case)


def unsafe_floor(case):
    """PlCheckUnsafeFloor uses r3 of GetActTileRelativeR1 when the act tile has bit 0x4000. Player entity and its work in r0 and r1."""
    m = Map(case)
    at, x, y = m.entity()
    m.fill(x, y + 3)
    case.args = (at, case.symbols["playerWork"])
    case.put(case.symbols["playerWork"] + 0x8b & ~3, case.rng.getrandbits(32))
    case.put((case.symbols["playerWork"] + 0x8b & ~3) + 4, case.rng.getrandbits(32))


# The boomerang

def snapshot(cpu, at):
    return tuple(cpu.read(at + o, s) for o, s in ((0x0c, 4), (0x14, 1), (0x17, 1), (0x2b, 1), (0x30, 4), (0x34, 4), (0x50, 2), (0x41, 1)))


def record(name, arguments, entity, keeps_r0=False, change=None):
    """Stands in for a routine that calls far into the game: remembers its arguments and the state of the boomerang."""
    def run(cpu, seen):
        if change:
            change(cpu, len(seen))
        seen.append((name, tuple(cpu.r[:arguments]), snapshot(cpu, entity)))
        rng = random.Random(len(seen))
        for i in range(1 if keeps_r0 else 0, 4):
            cpu.r[i] = rng.getrandbits(32)
        cpu.r[12] = rng.getrandbits(32)
    return run


def boomerang(case):
    m = Map(case)
    rng = case.rng
    at, x, y = m.entity(rng.random() < 0.5)
    if rng.random() < 0.15:  # left of or above the world
        x = rng.choice((x, 0, 1, 0xffff, 0x8000, 0x7fff))
        y = rng.choice((y, 0, 1, 0xffff, 0x8000, 0x7fff))
        case.put(at + 0x32, x, 2)
        case.put(at + 0x36, y, 2)
    m.fill(x, y)
    case.put(at + 0x0b, rng.choice((0, 0, 1, 0x80)), 1)
    case.put(at + 0x0c, rng.choice((0x280, 0x1c0, 0x180, 0x178, 0x188, 8, 0, 0x10000, -0x10)))
    case.put(at + 0x14, 2, 1)
    case.put(at + 0x17, rng.choice((0, 1, 2, 11, 12, 13, 14, 30, rng.randrange(256))), 1)
    case.put(at + 0x2a, rng.randrange(16), 1)
    case.put(at + 0x2b, rng.randrange(32), 1)
    case.put(at + 0x41, rng.choice((0, 0, 0, 1, 0x80, 0x94)), 1)
    thrower = case.entity(1)
    case.put(at + 0x54, thrower)
    seed = rng.random()

    def change(cpu, count):
        """A hit rewrites cells and could touch the boomerang."""
        r = random.Random(f"{seed} {count}")
        for dx in (-16, 0, 16):
            for dy in (-16, 0, 16):
                if r.random() < 0.2:
                    layer = cpu.symbols[r.choice(("bgBuffLayer1", "bgBuffLayer2"))]
                    cpu.write(layer + 4 + 2 * m.cell(x + dx, y + dy), 2, r.choice((0x4047, 0x4009, 0x410d, 1, 2)))
                    cpu.write(layer + 0x2004 + m.cell(x + dx, y + dy), 1, r.choice((0, 15, 255)))
        if r.random() < 0.1:
            cpu.write(at + r.choice((0x17, 0x41, 0x2a)), 1, r.choice((0, 1, 12, 13, 2)))

    case.hooks["HitCell"] = record("HitCell", 4, at, True, change)
    case.hooks["_Z10EnqueueSFXi"] = record("EnqueueSFX", 1, at)
    case.hooks["RemoveCheckSlot"] = record("RemoveCheckSlot", 1, at, rng.random() < 0.5)
    case.hooks["PutObjWork"] = record("PutObjWork", 1, at)
    case.args = (at,)
    return at, x, y, thrower


def boomerang_return(case):
    at, x, y, thrower = boomerang(case)
    rng = case.rng
    case.put(at + 0x17, rng.choice((0, 0, 0, 0, 1, 12, 255)), 1)
    for axis, value in ((0x32, x), (0x36, y)):
        case.put(thrower + axis, value + rng.choice((0, rng.randint(-5, 5), rng.randint(-5, 5), rng.randint(-5, 5), rng.randint(-200, 200))), 2)
        case.put(thrower + axis - 2, rng.getrandbits(16), 2)
    case.put(thrower + 0x50, rng.choice(LAYERS), 2)


def set_cell_kind(case):
    by_cell(case)
    case.args = (case.rng.choice(KINDS[:5]), *case.args)


def hazard(case):
    """GetTileHazardType: looks at the middle of the hitbox."""
    m = Map(case)
    at, x, y = m.entity()
    case.put(at + 0x48, case.symbols["plHitbox"])
    case.put(at + 0x3a, case.rng.choice((0, 0, 5)), 2)
    case.put("gameState", case.rng.getrandbits(32))
    for dy in range(-32, 33, 16):
        m.fill(x, y + dy)
    case.args = (at,)


def hit_kind(case):
    by_cell(case)
    case.args = (*case.args, case.rng.randrange(10))


def hit_cell(case):
    """The real HitCell, which looks at the cell through GetCellKindAtWorldCoords. What it creates and rewrites is only recorded."""
    m = Map(case)
    at, x, y = m.entity()
    m.fill(x, y)
    for name in ("bgBuffLayer1", "bgBuffLayer2"):  # a cell that reacts to a hit
        if case.rng.random() < 0.8:
            case.put(case.symbols[name] + 4 + 2 * m.cell(x, y), 5, 2)
            case.put(case.symbols[name] + 0x5004 + 2 * 5, HIT_KINDS[case.rng.randrange(len(HIT_KINDS))], 2)
    effect = case.rng.choice((0, case.entity(4), case.entity(4)))

    def get_object(cpu, seen):
        seen.append(("GetObjWork",))
        cpu.r[:4] = [effect, 11, 12, 13]

    case.hooks["GetObjWork"] = get_object
    for name, count in (("RegistObjWork", 2), ("RewCell", 3), ("RewCellBack", 2)):
        case.hooks[name] = record(name, count, at)
    case.args = (at, case.rng.randrange(10))


# r1 to r3 and the flags are only named because these are called through a table, Boomerang uses r0
STEP = ("r1", "r2", "r3", "r12", "n", "z", "c", "v")

TESTS = {  # routine: (generator, cases, compare the result; for ":asm" the registers to leave out)
    "_Z11GetCellKindtt": (by_cell, 400, True),
    # r2 and r3: only named through the return of a routine from a table, no caller reads them
    "_Z11GetCellKindtt:asm": (by_cell, 400, ("r2", "r3")),
    "_Z24GetCellKindAtWorldCoordsiit": (by_position, 400, True),
    "_Z24GetCellKindAtWorldCoordsiit:asm": (by_position, 400, ("r2", "r3")),
    "_Z27GetCellKindRelativeToEntityP9OBJ_WORK_ii": (by_entity_offset, 400, True),
    "_Z19GetCellKindAtEntityP9OBJ_WORK_": (by_entity, 400, True),
    "_Z10GetActTilett": (by_cell, 400, True),
    "GetActTileAtWorldCoords": (by_position_signed, 400, True),
    "GetActTileAtWorldCoords:asm": (by_position, 400, ("r3",)),
    "_Z26GetActTileRelativeToEntityP9OBJ_WORK_ss": (by_entity_offset, 400, True),
    "_Z26GetActTileRelativeToEntityP9OBJ_WORK_ss:asm": (by_entity_offset, 400, ()),
    "_Z18GetActTileAtEntityP9OBJ_WORK_": (by_entity, 400, True),
    "_Z16GetCollisionDatatt": (by_cell, 400, True),
    "GetCollisionDataAtWorldCoords": (by_position_signed, 400, True),
    "_Z32GetCollisionDataRelativeToEntityP9OBJ_WORK_ii": (by_entity_offset, 400, True),
    "_Z32GetCollisionDataRelativeToEntityP9OBJ_WORK_ii:asm": (by_entity_offset, 400, ()),
    "_Z24GetCollisionDataAtEntityP9OBJ_WORK_": (by_entity, 400, True),
    "_Z21GetActTileForCellKindi": (act_tile_for_kind, 400, True),
    "_Z21GetActTileForCellKindi:asm": (act_tile_for_kind, 400, ("r3",)),
    "GetCellKindForTileIndex": (kind_for_tile, 400, True),
    "GetCellKindRelativeR1:asm": (by_entity_offset, 400, ("r3",)),  # r3: passed on to the hazard functions, which do not read it
    # r2: no caller reads it. r3: only PlCheckUnsafeFloor, and only to find out that it is no floor type, see its own test
    "GetActTileRelativeR1:asm": (by_entity_offset, 400, ("r2", "r3")),
    "GetActTileAtEntityR1:asm": (by_entity, 400, ("r3",)),
    "GetCollisionDataRelativeR1:asm": (by_entity_offset, 400, ()),
    "GetCollisionDataR1:asm": (by_cell_r1, 400, ()),
    "UpdateProjectileLayer:asm": (projectile_layer, 400, ("r3",)),
    "PlCheckUnsafeFloor:asm": (unsafe_floor, 1000, ()),
    # Other assembly callers with their real code: would show a register that they need and that was left out above
    "CheckLayerTransition": (by_entity, 400, False),
    "_Z21ResolveCollisionLayerP9OBJ_WORK_": (by_entity, 400, False),
    "GetTileHazardType": (hazard, 400, True),
    "CanHitCell": (hit_kind, 400, True),
    "HitCellAtEntity:asm": (hit_cell, 400, ()),
    # Assembly that uses layerCellMaps and layerCollisionMaps
    "_Z11SetCellKindmtm": (set_cell_kind, 200, False),
    "SetCollisionData": (set_cell_kind, 200, False),
    "boomerang_hitCell:asm": (boomerang, 400, ()),
    "boomerang_move:asm": (boomerang, 1000, STEP),
    "boomerang_return:asm": (boomerang_return, 1000, STEP),
}
