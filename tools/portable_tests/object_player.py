"""Random cases for gba_object_player.cpp: the normal action and the main function of the players. What they call far into the game is
replaced; the replacements change the fields that are read again afterwards, and come back in all the ways the real ones have."""
import importlib.util
import random
from pathlib import Path

spec = importlib.util.spec_from_file_location("tests_object", Path(__file__).parent / "object.py")
objects = importlib.util.module_from_spec(spec)
spec.loader.exec_module(objects)
BOX, WORK = objects.BOX, objects.WORK

ACTIONS = ("PlInit", "PlNormal", "PlCarried", "PlHole", "PlLedgeJump", "PlPushBlock", "PlBonk", "PlSlopeDash", "PlGetItem", "PlKobito", "PlDead",
           "PlSlopeExit", "PlLiftBlock", "PlFrozen", "PlMotion", "PlAutoWalk", "PlPullBlock", "PlDrown", "PlSink", "PlRideBoat", "PlWarpOut")
# Values that matter: (offset, size, values, chance that a field has one of them instead of a random value)
ENTITY_FIELDS = ((0x0c, 4, (1, 2, 3, 4, 5, 6, 7, 0x41, 0x42, 0x180, 0x1000, 0, 0xffffff00), 0.9), (0x29, 1, (0, 1, 2, 3, 0x80), 0.8),
                 (0x2a, 1, tuple(range(8)), 1), (0x2b, 1, (0, 8, 0x1f, 0x80, 0xff), 0.5), (0x42, 1, (0, 0, 0, 0, 1, 0xff), 1), (0x3c, 1, (0, 0x80, 0xff, 0x7f), 0.5))
PLAYER_FIELDS = (
    (0x00, 1, (0x5c, 0x5d, 0), 1), (0x02, 1, (0, 0, 0, 0, 0x81, 0x41, 0x03, 0x13, 0x07, 0x0b, 0x01, 0x21), 1), (0x03, 1, (0, 0, 1), 1), (0x04, 1, (0, 0, 1), 1),
    (0x07, 1, (0, 0, 0, 0x7f, 0x80), 1), (0x0a, 1, (0, 0, 0, 0, 1, 0x10, 0x80, 0x11), 1), (0x0b, 1, (0, 0, 1), 1), (0x0c, 1, (0,), 1),
    (0x0d, 1, (0, 8, 0x1f, 0xff, 0xff), 1), (0x0f, 1, (0, 0, 0, 1, 0x40, 0x3f, 0x80, 0xc1), 1), (0x12, 1, (0x6c, 0x6c, 0xff, 4, 0x6d, 5), 1),
    (0x1b, 1, (0, 0, 0, 1, 0x10, 0x90, 0x80, 0xef), 1), (0x1e, 1, (0, 0, 0, 0x1f, 0x20, 0x80, 0x40), 1), (0x21, 1, (0, 0, 1), 1),
    (0x26, 1, (0, 0, 0, 1, 1, 0x81, 8, 0x11, 0x88), 1), (0x36, 2, (0, 0, 0, 0x400, 4, 1, 0x10, 0x1000, 0xfbeb, 0x3fb), 1),
    (0x3e, 1, tuple(range(256)), 1), (0x89, 1, (0, 1, 1, 2, 0xf0), 1), (0x8b, 1, (0, 0, 0x0f, 2, 1, 0x7f, 0x80), 1))


# Called by the C++ as C functions, which keep r4 to r11
C_FORMS = ("PlCheckNewState", "PlRunFloorHandler", "PlCheckLedgeJump", "PlUpdateBootsDash", "PlUpdateKnockback", "PlUpdateAnimation", "PlReadInputDirection",
           "_Z22UpdateAnimationLoadGfxP9OBJ_WORK_h", "_Z10DrawEntityP9OBJ_WORK_", "_Z6PlMainP9OBJ_WORK_", "SetSortPriority")


def put_fields(rng, put, at, fields, chance=1.0):
    for offset, size, values, often in fields:
        if rng.random() < chance:
            put(at + offset, size, rng.choice(values) if rng.random() < often else rng.getrandbits(8 * size))


class Player:
    def __init__(self, case):
        self.case, self.rng = case, case.rng
        rng = case.rng
        self.type = rng.randrange(4)
        self.at = case.entity(0)
        self.other = case.entity(1)
        objects.entity(case, 0)
        objects.entity(case, 1)
        for i in range(4):
            for k in range(0, WORK, 4):
                case.put(case.symbols["playerWork"] + WORK * i + k, rng.getrandbits(32))
        self.work = case.symbols["playerWork"] + WORK * self.type
        put = lambda at, size, value: case.put(at, value, size)
        put_fields(rng, put, self.at, ENTITY_FIELDS)
        put_fields(rng, put, self.work, PLAYER_FIELDS)
        case.put(self.at + 0x0a, self.type, 1)
        case.put(self.work + 0x28, self.at)
        case.put(self.at + 0x54, self.other)
        self.magnet()
        objects.sounds(case, True)
        for i in range(0, 0x8c, 4):  # what stands behind the sound queue, which the stroke reads
            case.put(case.symbols["data_02134944"] + 0x10 + i, rng.choice((0, rng.getrandbits(32))))
        for i in (7, 10, 15):
            case.put(case.symbols["data_02134944"] + i, rng.choice((0, 0, 0, 0x10, 0x40, 0x80)), 1)
        case.put("keysPressed", rng.choice((0, 1, 1, 2, 2, 3, 0xfffc, rng.getrandbits(16))), 2)
        self.change = rng.choice((0, 0, 0.03, 0.1))
        case.args = (self.at,)
        case.registers = {i: rng.getrandbits(32) for i in range(4, 12)}

    def magnet(self):
        """The player who pulls: near the limits of its reach, mostly looking here and with the glove in use."""
        case, rng = self.case, self.rng
        kind = rng.randrange(4)
        side = rng.randrange(4)
        reach = ((0x20, 0xff), (0xff, 0x20))[side & 1]
        ahead = ((0, -1), (1, 0), (0, 1), (-1, 0))[side]
        place = [objects.coordinate(rng), objects.coordinate(rng)]
        for i, offset in enumerate((0x32, 0x36)):
            distance = ahead[i] * rng.randrange(1, 0x102) if ahead[i] else rng.choice((0, 0, rng.randrange(-40, 40), reach[i], -reach[i] - 1))
            objects.half(case, self.other + offset, place[i])
            objects.half(case, self.at + offset, place[i] + distance)
        case.put(self.other + 0x0a, kind, 1)
        case.put(self.other + 0x2a, side * 2 + rng.randrange(2), 1)
        case.put(self.other + 0x50, 0xc000, 2)
        case.put(self.at + 0x50, rng.choice((0, 0x4000, 0x8000, 0xc000)), 2)
        if kind != self.type:
            case.put(case.symbols["playerWork"] + WORK * kind + 0x0f, rng.choice((1, 1, 0x81, 0xfe)), 1)

    def hook(self, name, arguments=1, way=None, c=False, result=None, keep_player=True, log=None):
        """way: "zero", "not zero": how an assembly routine answers; "leave": it returns from its caller. c: a C function."""
        at, work, change, seed = self.at, self.work, self.change, self.rng.getrandbits(32)

        def run(cpu, seen):
            seen.append((log or name, tuple(cpu.r[:arguments]), tuple(cpu.read(a + i, 4) for a, n in ((at, 0x80), (work, WORK)) for i in range(0, n, 4))))
            rng = random.Random(f"{seed} {len(seen)}")
            put = lambda a, size, value: cpu.write(a, size, value)
            put_fields(rng, put, at, ENTITY_FIELDS, change)
            put_fields(rng, put, work, PLAYER_FIELDS, change)
            plain = c or cpu.portable and name in C_FORMS and cpu.r[15] & ~1 == cpu.symbols[name] & ~1
            for i in range(4 if plain or name == "HitCellAtEntity" else 12):  # HitCell keeps r4 to r7
                cpu.r[i] = rng.getrandbits(32)
            if c:
                if result is not None:
                    cpu.r[0] = result
                return None
            cpu.r[0] = at
            cpu.r[1] = work if keep_player else rng.getrandbits(32)
            cpu.z = way == "zero" if way in ("zero", "not zero") else rng.getrandbits(1)
            if way == "pop":  # an assembly routine in both builds that drops the return address of its caller
                cpu.r[14] = cpu.read(cpu.r[13], 4)
                cpu.r[13] += 4
            return way if way in ("leave", "stay") else None
        self.case.hooks[name] = run


PLAIN = {"PlUpdateItems": 2, "PlJumpMain": 2, "PlWalkMove": 1, "PlIceMove": 1, "PlSetDirFromInput": 1, "PlSetSlideFromInput": 1, "PlSetWalkMotion": 1,
         "PlSetStandMotion": 1, "PlCheckStuckInWall": 1, "PlUpdateKnockback": 1, "PlSetWallFlagsCore": 1}


def normal_hooks(p, real_states=True):
    """Replaces everything that PlNormal calls in the game."""
    rng, case = p.rng, p.case
    for name, arguments in PLAIN.items():
        p.hook(name, arguments)
    for name in ("PlIceMove", "PlSetSlideFromInput", "PlWalkMove", "PlCheckStuckInWall", "PlUpdateKnockback", "PlJumpMain"):
        p.hook(name, PLAIN[name], keep_player=False)  # PlNormal looks the player up again
    p.hook("PlCheckDeath", way=rng.choice(("zero",) + ("not zero",) * 15))
    p.hook("PlStartDead", way="pop")
    p.hook("PlCheckInteract", 2, way=rng.choice(("zero", "not zero", "not zero", "not zero")))
    if real_states and rng.random() < 0.3:
        # the real PlCheckNewState, which runs the main function for the new state
        case.put(p.work + 0x0c, rng.choice((0, 0, 1, 20)), 1)
        p.hook("_Z6PlMainP9OBJ_WORK_", log="main")
        p.change = 0
    else:
        calls = rng.choice((("stay",) * 2, ("stay",) * 2, ("stay",) * 2, ("leave",) * 2, ("stay", "leave")))
        state = {}
        for i in range(2):
            p.hook("PlCheckNewState", way=calls[i])
            state[i] = case.hooks["PlCheckNewState"]
        count = lambda seen: sum(s[0] == "PlCheckNewState" for s in seen)
        case.hooks["PlCheckNewState"] = lambda cpu, seen: state[min(1, count(seen))](cpu, seen)
    p.hook("PlRunFloorHandler", way=rng.choice(("leave",) + ("stay",) * 7))
    p.hook("PlCheckLedgeJump", 2, way=rng.choice(("leave",) + ("stay",) * 5))
    p.hook("PlUpdateBootsDash", way=rng.choice(("leave",) + ("stay",) * 7))
    p.hook("_Z22UpdateAnimationLoadGfxP9OBJ_WORK_h", 2)
    p.hook("JoyCdirSet", c=True)
    p.hook("FrontCheck", 2, c=True, result=rng.choice((0, 1, 2, 2, 3)))
    p.hook("SetSortPriority", 2)


def normal(case):
    normal_hooks(Player(case))


def quiet(p):
    """Nothing in the way of the last part of PlNormal."""
    case, rng = p.case, p.rng
    p.change = 0
    for offset in (0x02, 0x07, 0x0a, 0x0c, 0x0f):
        case.put(p.work + offset, 0, 1)
    case.put(p.at + 0x42, 0, 1)
    case.put(p.work + 0x36, rng.choice((0, 0, 0x400)), 2)


def swimming(case):
    p = Player(case)
    rng = case.rng
    quiet(p)
    case.put(p.work + 0x26, rng.choice((1, 1, 0x81, 8, 0x11, 0x88)), 1)
    if rng.random() < 0.3:
        case.put(p.work + 0x07, rng.choice((0x80, 0x7f)), 1)
    normal_hooks(p)
    for name in ("PlCheckNewState", "PlRunFloorHandler", "PlCheckLedgeJump", "PlUpdateBootsDash"):
        p.hook(name, way="stay")
    p.hook("PlCheckInteract", 2, way="not zero")
    p.hook("PlCheckDeath", way="not zero")
    p.hook("FrontCheck", 2, c=True, result=0)


def walking(case):
    p = Player(case)
    rng = case.rng
    quiet(p)
    case.put(p.work + 0x26, 0, 1)
    which = rng.randrange(6)  # at most one reason not to walk
    if which == 0:
        case.put(p.work + 0x07, rng.choice((0x80, 0x7f)), 1)
    elif which == 1:
        case.put(p.work + 0x0a, rng.choice((1, 0x10, 0x80, 0xef)), 1)
    elif which == 2:
        case.put(p.work + 0x0f, rng.choice((0x40, 0x3f)), 1)
    normal_hooks(p)
    for name in ("PlCheckNewState", "PlRunFloorHandler", "PlCheckLedgeJump", "PlUpdateBootsDash"):
        p.hook(name, way="stay")
    p.hook("PlCheckInteract", 2, way="not zero")
    p.hook("PlCheckDeath", way="not zero")
    p.hook("FrontCheck", 2, c=True, result=0)


def main_hooks(p):
    rng, case = p.rng, p.case
    case.put(p.at + 0x14, rng.choice((0, 1, 1, 1, 9, 9, 2, rng.randrange(21))), 1)
    case.put(p.at + 0x38, rng.choice((0, 0, 0, 1, 0xffff0000)))
    case.put("objActionsFrozen", rng.choice((0, 0, 1, 0x80)), 1)
    for name in ACTIONS:
        p.hook(name, log=name)
    p.hook("BeforePlayer", c=True)
    p.hook("PlReadInputDirection")
    p.hook("HitCellAtEntity", 2)
    p.hook("PlUpdateAnimation")
    p.hook("FrontCheckAF", 2, c=True, result=rng.getrandbits(1))
    p.hook("_Z10DrawEntityP9OBJ_WORK_")


def main(case):
    main_hooks(Player(case))


def main_normal(case):
    """PlMain with the real PlNormal in it. A new state runs PlMain again from inside, with another action."""
    p = Player(case)
    rng = case.rng
    main_hooks(p)
    case.put(p.at + 0x14, 1, 1)
    case.put("objActionsFrozen", 0, 1)
    normal_hooks(p, False)
    del case.hooks["PlNormal"]
    if rng.random() < 0.7:
        p.change = 0
        main_hooks(p)
        case.put(p.at + 0x14, 1, 1)
        case.put("objActionsFrozen", 0, 1)
        normal_hooks(p, False)
        del case.hooks["PlNormal"]
        del case.hooks["PlCheckNewState"]
        case.put(p.work + 0x0c, rng.choice((0, 2, 2, 5, 9, 20)), 1)
        case.put(p.work + 0x36, rng.choice((0, 0, 0x1000)), 2)


def cost(case):
    case.put(case.symbols["gameState"] + 0x50, case.rng.choice((case.rng.randrange(12), case.rng.randrange(256))), 1)


def pulled(case):
    """Pulled by the glove of another player, close to it, so that the offsets of the target decide about the direction."""
    p = Player(case)
    rng = case.rng
    quiet(p)
    case.put(p.work + 0x0f, rng.choice((0x80, 0xff)), 1)
    side = rng.randrange(4)
    ahead = ((0, -1), (1, 0), (0, 1), (-1, 0))[side]
    for i, offset in enumerate((0x32, 0x36)):
        place = rng.randrange(0x100, 0x300)
        objects.half(case, p.other + offset, place)
        objects.half(case, p.at + offset, place + (ahead[i] * rng.randrange(8, 0x60) or rng.randrange(-8, 9)))
    case.put(p.other + 0x2a, side * 2 + rng.randrange(2), 1)
    case.put(p.at + 0x50, 0xc000, 2)
    normal_hooks(p)


def mixed(case):
    """The kinds of cases for PlNormal."""
    case.rng.choice((normal, normal, swimming, swimming, walking, walking, pulled))(case)


def mixed_main(case):
    case.rng.choice((main, main_normal))(case)


NONE = ("r0", "r1", "r2", "r3")
TESTS = {
    # ":asm" because the original changes r4 to r7, which its only caller PlMain allows; PlMain uses no result
    "PlNormal:asm": (mixed, 3000, NONE),
    "_Z6PlMainP9OBJ_WORK_": (mixed_main, 1200, False),
    "_Z6PlMainP9OBJ_WORK_:asm": (mixed_main, 300, NONE[1:]),
    "PlGetReviveCost": (cost, 60, True),
}
