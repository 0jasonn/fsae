"""Random cases for gba_enemy_move.cpp and gba_enemy_line.cpp."""
FREE = 0x02300000
BOX = FREE + 0x12000
LAYERS = (0x0000, 0x4000, 0x8000, 0xc000)
CELLS = (1, 2, 4, 8, 3, 5, 10, 12, 15, 0x0e, 0x10, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0xfe, 0xff, 0xff)  # next to every limit
STRAIGHT = (0, 8, 0x10, 0x18)
BESIDE = (1, 7, 9, 15, 17, 23, 25, 31)
WORK = 0x94  # size of PlayerData


class World:
    """An entity in the map, with its own hitbox."""

    def __init__(self, case, small=False):
        self.case, self.rng = case, case.rng
        rng = case.rng
        self.origin = tuple(rng.choice((0, 0x100, rng.randrange(0x400))) if small else rng.choice((0, rng.getrandbits(16))) for _ in range(2))
        case.put(case.symbols["mapState"] + 0x18, self.origin[0], 2)
        case.put(case.symbols["mapState"] + 0x1a, self.origin[1], 2)
        self.cells = set()
        self.solid = rng.choice((0.1, 0.5, 0.5, 0.9))
        self.at = self.entity(0)
        self.place = tuple(o + rng.choice((rng.randrange(0x400), rng.randrange(64) * 16 + rng.choice((0, 1, 7, 8, 15)))) & 0xffff for o in self.origin)
        self.put_place(self.at, self.place)
        self.box = [rng.choice((0, 0, rng.randint(-10, 10), rng.randint(-128, 127))) for _ in range(2)]
        self.box += [rng.choice((0, 1, rng.randint(1, 16), rng.randint(1, 16), rng.randrange(256))) for _ in range(6)]
        for i, value in enumerate(self.box):
            case.put(BOX + i, value & 0xff, 1)
        case.put(self.at + 0x48, BOX)

    def entity(self, number):
        at = self.case.entity(number)
        for i in range(0, 0x80, 4):
            self.case.put(at + i, self.rng.getrandbits(32))
        return at

    def put_place(self, at, place):
        for offset, value in zip((0x32, 0x36), place):
            self.case.put(at + offset, value & 0xffff, 2)

    def fill_cell(self, column, row):
        cell = (column & 0x3f) | (row & 0x3f) << 6
        if cell in self.cells:
            return
        self.cells.add(cell)
        for name in ("bgBuffLayer1", "bgBuffLayer2"):
            value = self.rng.choice(CELLS) if self.rng.random() < self.solid else 0
            self.case.put(self.case.symbols[name] + 0x2004 + cell, value, 1)

    def fill_probes(self):
        """The cells of every point that a wall test looks at, and some that it should not."""
        x, y = (self.place[i] - self.origin[i] + self.box[i] for i in range(2))
        for dx in {0, self.box[2], -self.box[2], self.box[4], -self.box[4]}:
            for dy in {0, self.box[3], -self.box[3], self.box[5], -self.box[5]}:
                self.fill_cell(x + dx >> 4, y + dy >> 4)


def moving(case, directions=range(32)):
    w = World(case)
    w.fill_probes()
    rng = case.rng
    case.put(w.at + 0x0c, speed(rng))
    case.put(w.at + 0x2b, rng.choice((rng.choice(directions), rng.choice(STRAIGHT), rng.choice(BESIDE))), 1)
    case.put(w.at + 0x2c, walls(rng), 2)
    case.put(w.at + 0x50, rng.choice(LAYERS) | rng.getrandbits(14), 2)
    case.args = (w.at,)
    return w


def speed(rng):
    return rng.choice((0, 0x100, 0x280, 1, -1, rng.randint(-0x400, 0x400), rng.randint(-0x8000, 0x7fff), rng.getrandbits(32)))


def walls(rng):
    return rng.choice((0, rng.getrandbits(16), rng.getrandbits(16) & rng.getrandbits(16), rng.getrandbits(16) & rng.getrandbits(16) & rng.getrandbits(16),
                       1 << rng.randrange(16)))


def by_direction(case):
    """Moves by e->direction: 0 to 31, or with bit 7 when the object stands still. 32 to 127 read behind wallMasksByDirection."""
    moving(case, list(range(32)) * 4 + list(range(128, 256)))


def by_arguments(case):
    w = moving(case)
    case.args = (w.at, speed(case.rng), case.rng.choice((case.rng.randrange(32), case.rng.choice(STRAIGHT + BESIDE))), walls(case.rng))


def tama(case):
    """The assembly of the tama objects, which uses LinearMoveStep. At 0xfff0 and above they stop."""
    w = moving(case)
    case.put(w.at + 0x48, case.symbols["plHitbox"])


def player_step(case):
    """PlMoveStep with type2 bit 7: without the wall test of the players."""
    w = moving(case, list(range(32)) * 4 + list(range(128, 256)))
    case.put(w.at + 0x0b, 0x80 | case.rng.randrange(128), 1)


def slide(case):
    w = moving(case)
    rng = case.rng
    if rng.random() < 0.7:  # a wall in front and some of the corners
        side = rng.choice((0, 4, 8, 12))
        case.put(w.at + 0x2c, (rng.randrange(1, 8) << side + 1) | rng.choice((0, 0, rng.choice((2, 4, 8)) << rng.choice((0, 4, 8, 12)))), 2)
    case.args = (w.at, speed(rng), rng.choice((rng.choice(STRAIGHT), rng.choice(STRAIGHT), rng.randrange(32), rng.randrange(128, 256))))


def knockback(case):
    w = moving(case)
    rng = case.rng
    case.put(w.at + 0x3e, rng.choice((rng.randrange(32), rng.choice(STRAIGHT + BESIDE))), 1)
    case.put(w.at + 0x42, rng.choice((0, 1, 2, 0x7f, 0x80, 0xff, 0xfe, rng.randrange(256))), 1)


# Lines and targets

def near(rng, reach):
    """A distance that is likely to be just inside or outside of -reach to reach."""
    return rng.choice((0, rng.randint(-reach, reach), rng.randint(-reach, reach), -reach - 1, -reach, reach, reach + 1, rng.randint(-200, 200)))


def players(case, e, place, reach):
    """Four players near a place."""
    rng = case.rng
    targets = []
    for i in range(4):
        at, work = e.entity(1 + i), case.symbols["playerWork"] + WORK * i
        where = tuple(place[k] + near(rng, reach[k]) & 0xffff for k in range(2))
        e.put_place(at, where)
        case.put(at + 0x0a, i, 1)
        case.put(at + 0x45, rng.choice((0, 1, 6, 6, 6, 24)), 1)
        case.put(at + 0x50, rng.choice(LAYERS[1:] + LAYERS[3:] + LAYERS) | rng.getrandbits(14), 2)
        case.put(work + 0x28, rng.choice((0,) + (at,) * 9))
        case.put(case.symbols["playerKeysPrev"] + 2 * i, rng.choice((0, 0, 0xefff, 0x1000, rng.getrandbits(16))), 2)
        targets.append((at, where))
    case.put("frameCounter", rng.getrandbits(16), 2)
    case.put(e.at + 0x50, rng.choice(LAYERS[1:] + LAYERS[3:] + LAYERS) | rng.getrandbits(14), 2)
    return targets


def line(case):
    """An enemy and a target in a straight line, with few walls between."""
    rng = case.rng
    w = World(case, True)
    w.solid = 0
    width = rng.choice((10, 12, 14, 16, 0, 1, rng.randrange(40)))
    kind = rng.random()
    if kind < 0.05:  # the line starts outside of the map
        w.place = tuple(w.origin[i] + rng.choice((rng.randrange(-20, 20), 0x200)) & 0xffff for i in range(2))
    elif kind < 0.2:  # the start of a line up or left does not get below 0
        w.origin = (0, 0)
        case.put(case.symbols["mapState"] + 0x18, 0)
        w.place = tuple(rng.choice((rng.randrange(8), rng.randrange(0x60))) for _ in range(2))
        if kind < 0.1:  # so close to the edge that only a target almost in line can be on that side
            width = rng.randrange(3)
            w.place = rng.choice(((rng.randrange(8), 0x50), (0x50, rng.randrange(8))))
    w.put_place(w.at, w.place)
    targets = players(case, w, w.place, (width, 20))
    chosen = rng.randrange(4)
    target = targets[chosen][0]
    case.put("frameCounter", rng.getrandbits(14) << 2 | chosen, 2)
    axis = rng.randrange(2)  # the line runs along this one
    distance = rng.choice((rng.randint(-130, 130), rng.randint(-40, 40), rng.randint(-8, 8), rng.choice((-1, 1)) * (16 * rng.randrange(7) + 6 + rng.choice((7, 8, 9)))))
    aside = rng.randint(-width, width) if rng.random() < 0.85 else near(rng, width)
    where = [w.place[i] + (distance if i == axis else aside) for i in range(2)]
    if kind >= 0.05:
        where = [max(0, value) for value in where]
    w.put_place(target, where)
    if rng.random() < 0.85:  # a target that can be seen
        layer = rng.choice(LAYERS[1:])
        case.put(target + 0x45, rng.randrange(1, 25), 1)
        case.put(target + 0x50, layer | rng.getrandbits(14), 2)
        case.put(w.at + 0x50, rng.choice((layer, 0xc000)) | rng.getrandbits(14), 2)
        case.put(case.symbols["playerWork"] + WORK * chosen + 0x28, target)
        case.put(case.symbols["playerKeysPrev"] + 2 * chosen, 0xefff & rng.getrandbits(16), 2)
    # Walls: often none, or one cell of the line, most of all the last ones
    a = [p[axis] - w.origin[axis] for p in (w.place, where)]
    end = a[1] >> 4
    across = ((w.place[1 - axis] + where[1 - axis]) // 2 - w.origin[1 - axis]) >> 4
    spots = [end, end, end + 1, end - 1, a[0] >> 4, rng.randint(min(a) >> 4, max(a) >> 4)]
    for spot in rng.sample(spots, rng.choice((0, 1, 1, 1, 2, 6))):
        for name in ("bgBuffLayer1", "bgBuffLayer2"):
            cell = (spot, across + rng.choice((0, 0, 0, 0, 1, -1)))[:: 1 if axis == 0 else -1]
            if 0 <= cell[0] < 64 and 0 <= cell[1] < 64:
                case.put(case.symbols[name] + 0x2004 + cell[0] + 64 * cell[1], rng.choice(CELLS + (1, 2, 4, 8, 0x0f, 0x1f, 0x20)), 1)
    return w, width, target


def target_line(case):
    w, width, target = line(case)
    case.args = (w.at, width, case.rng.choice([target] * 20 + [0]))


def player_line(case):
    w, width, _ = line(case)
    case.args = (w.at, width)


def in_range(case):
    rng = case.rng
    w = World(case)
    size = [rng.choice((0, 0x30, 0x40, 0x60, rng.randrange(256))) for _ in range(2)]
    players(case, w, w.place, size)
    case.args = (w.at, *size)


def direction_to(case):
    w = World(case)
    targets = players(case, w, w.place, (8, 8))
    case.args = (w.at, case.rng.choice(targets)[0])


def frame_player(case):
    w = World(case)
    players(case, w, w.place, (8, 8))


# Other tests with the real code of assembly callers would show a register that they need and that is left out here
TESTS = {  # routine: (generator, cases, compare the result; for ":asm" the registers to leave out)
    "_Z13KnockbackMoveP9OBJ_WORK_": (knockback, 600, False),
    "KnockbackMoveFlying": (knockback, 600, False),
    "_Z16ProcessMovement0P9OBJ_WORK_": (by_direction, 800, True),
    "_Z23ProcessMovement0ReflectP9OBJ_WORK_": (by_direction, 600, True),
    "_Z16ProcessMovement2P9OBJ_WORK_": (by_direction, 800, True),
    "_Z16ProcessMovement2P9OBJ_WORK_:asm": (by_direction, 100, ("r2", "r3")),  # named through the end of set00_init, which returns nothing
    "_Z23ProcessMovement2ReflectP9OBJ_WORK_": (by_direction, 600, True),
    "_Z23ProcessMovement1ReflectP9OBJ_WORK_": (by_direction, 600, True),
    "_Z23ProcessMovement1ReflectP9OBJ_WORK_:asm": (by_direction, 100, ("r0", "r2")),  # the same
    "ProcessMovement4": (by_direction, 600, False),
    "_Z16LinearMoveUpdateP9OBJ_WORK_": (by_direction, 1000, False),
    "_Z19LinearMoveDirectionP9OBJ_WORK_lh": (by_arguments, 1000, False),
    "_Z19LinearMoveDirectionP9OBJ_WORK_lh:asm": (by_arguments, 100, ()),
    "LinearMoveWithWalls": (by_arguments, 1000, False),
    "LinearMoveStep:asm": (by_direction, 800, ("r2", "r3")),  # both only between routines of the original gba_enemy
    # r1 to r3 are only named through the return of a routine from a table: every caller pops r0, none reads the others
    "LinearMoveSlide:asm": (slide, 1500, ("r1", "r2", "r3")),
    "tamaMove3": (tama, 300, True),
    "tamaMoveFree": (tama, 300, True),
    "PlMoveStep:asm": (player_step, 400, ("r1", "r2", "r3")),
    "_Z17CheckTargetInLineP9OBJ_WORK_iS0_": (target_line, 2000, True),
    "_Z21CheckTargetInShotLineP9OBJ_WORK_iS0_": (target_line, 2000, True),
    "_Z17CheckPlayerInLineP9OBJ_WORK_i": (player_line, 800, True),
    "_Z20GetFramePlayerEntityv": (frame_player, 50, True),
    "_Z17FindTargetInRangeP9OBJ_WORK_ii": (in_range, 600, True),
    "_Z20GetDirectionToEntityP9OBJ_WORK_S0_": (direction_to, 600, True),
}
